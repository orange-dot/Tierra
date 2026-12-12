# The simulator and its tools. Sources and per-program macros follow
# the V6.02 Makefile.in (removed in Phase 2c).
#
# Separate units (Phase 2b). V6.02 built tie_inc.c, arg_inc.c and the other
# *_inc.c files, unity builds that #included genio.c, portable.c, thrdana.c
# and queues.c. Here each program compiles those four files itself, as
# separate units, in the place of its *_inc.c, so every compilation context
# (-DTIERRA, -DARGTIE, ...) has its own objects.

inc = include_directories('.')   # -I. in V6.02

libm = cc.find_library('m')
# Nothing calls crypt() any more. Linked as V6.02 did, but Meson
# links with --as-needed, which drops it.
libcrypt = cc.find_library('crypt')

# The local XDR codec (Phase 2c, D7): the genebank and thread analysis
# structures and their encoding, without rpcgen or libtirpc. Compiled once,
# with the common flags and no program macro, as the XDR objects were.
# pic: false keeps the compiler's default (PIE), as in the autoconf build.
xdrcodec = static_library('xdrcodec', 'xdr_codec.c',
  include_directories: inc,
  implicit_include_directories: false,
  pic: false,
)

threads = dependency('threads')    # Phase 7: the epoch barrier
shared = ['genio.c', 'portable.c', 'thrdana.c', 'queues.c']

# Program: sources, macros, libraries. tieaudsrv.c is always part of tierra,
# and compiles to nothing without TIEAUDIO (D3).
x11 = [dependency('xaw7'), dependency('xt'), dependency('x11'),
       dependency('xmu')]
programs = {
  'tierra': [
    ['tierra.c', 'bookeep.c', 'diskbank.c', 'rambank.c'] + shared + [
     'decode.c', 'frontend.c', 'instruct.c', 'memalloc.c', 'memtree.c',
     'slicers.c', 'trand.c', 'tsetup.c', 'ttools.c', 'micromon.c',
     'operator.c', 'tieaudsrv.c', 'checkpoint.c', 'hostmap.c',
     'observer.c', 'multisoup.c', 'experiment.c', 's1a.c', 's1nn.c', 'world.c',
     'ecology.c', 'agora.c'],
    ['-DTIERRA', '-DFRONTEND=0'], [libm, libcrypt, threads]],
  'arg': [['arg.c'] + shared, ['-DARGTIE'], [libm]],
  'diffscan': [['diffscan.c'], ['-DDIFFSCAN', '-DANSI'], []],
  'reseq': [['reseq.c'], ['-DRESEQ', '-DANSI'], []],
  'genalign': [['genalign.c'] + shared + ['stralign.c'],
               ['-DGENALIGN'], []],
  'threadtree': [['threadtree.c'] + shared, ['-DTHREADTREE'],
                 x11 + [libm]],
  'probe': [['probe.c'] + shared, ['-DPROBE'], []],
  'soupupdtrc': [['soupupdtrc.c'] + shared, ['-DSOUPUPDTRC'], []],
  # The observer's headless client (Phase 4): the protocol header only.
  'tierra-observe': [['tierra-observe.c'], [], []],
  # The multi-soup launcher (Phase 7).
  'tierra-multi': [['tierra-multi.c'], [], [threads]],
}
# The audio clients: one file each, no XDR (TIEAUDIO=yes in V6.02).
if get_option('tieaudio')
  programs += {
    'tieaudcl': [['tieaudcl.c'], ['-DTIEAUDCL'], [libm,
      dependency('alsa')]],    # ALSA instead of OSS (Phase 8)
    'tie2pd': [['tie2pd.c'], ['-DTIE2PD'], [libm]],
  }
endif

# The MIDI bridge (Phase 8): when ALSA is there.
alsa = dependency('alsa', required: false)
if alsa.found()
  programs += {'tierra-midi': [['tierra-midi.c'], [], [alsa, libm]]}
endif

foreach name, p : programs
  # diffscan and reseq use no XDR; V6.02 linked them without the XDR
  # objects.
  noxdr = ['diffscan', 'reseq', 'tieaudcl', 'tie2pd', 'tierra-observe',
           'tierra-multi', 'tierra-midi']
  xdr = name in noxdr ? [] : [xdrcodec]
  executable(name, p[0],
    c_args: p[1],
    include_directories: inc,
    implicit_include_directories: false,
    dependencies: p[2],
    link_with: xdr,
  )
endforeach

# Unit test of ad(), mo() and the register arithmetic (Phase 3, step 5).
test('admo', executable('test_admo', '../tests/test_admo.c',
  c_args: ['-DTIERRA', '-DFRONTEND=0'],
  include_directories: inc,
  implicit_include_directories: false,
  build_by_default: false,
))
