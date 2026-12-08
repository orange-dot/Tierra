# s1a.py: test genomes for the S1-A instructions (docs/self-improvement-
# sketch.md, 9.1), shared by tools/s1a-check and tools/compare-exp.
#
# Variants of the ancestor 0080aaa for the 64-entry maps of gb-SI1-*:
#   movix   movii in the copy loop (line 51) becomes movix; dx is 4
#           (movDC, line 8), so in treat-64 every daughter is the
#           mother's genome XOR 4
#   rndD    also movDC (line 8) becomes rndD: dx is a stream value in
#           treat-64, and 0 in sham-64
#   rndD0   0081aaa: lines 4-8 (zero not0 shl shl movDC) become
#           rndD zero movDC not0 shl shl: one draw per life, then dx = 0,
#           and movix in the copy loop, so it breeds true in both maps
#           and executes both instructions (the gate cases of
#           tools/compare-exp)
# These are checks of the mechanism, not the S1 ancestor (M3).
#
# Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
# all of it, under the terms of the Tierra license in tierra/license.h.
import os

import expkit

KEY = 0x5449455252415831        # EXP_STREAM_KEY, tierra/experiment.c
GOLDEN = 0x9E3779B97F4A7C15
M64 = (1 << 64) - 1

MOVII = 'movii   ; 110 1a  51'
MOVDC = 'movDC   ; 110 18   8'


def ancestor():
    return open(os.path.join(expkit.ROOT, 'tierra/gb0/0080aaa.tie')).read()


HEAD80 = 'genotype: 0080aaa  genetic: 0,80'
HEAD81 = 'genotype: 0081aaa  genetic: 0,81'
# lines 4-8 of 0080aaa and their replacement in rndD0
SETUP = ('zero    ; 110 04   4', 'not0    ; 110 02   5',
         'shl     ; 110 03   6', 'shl     ; 110 03   7', MOVDC)
SETUP0 = ('rndD    ; 110 21   4 dx = a stream value',
          'zero    ; 110 04   5 put zero in cx',
          'movDC   ; 110 18   6 dx = 0, so that movix copies faithfully',
          'not0    ; 110 02   7 put 1 in first bit of cx',
          'shl     ; 110 03   8 shift left cx (cx = 2)',
          'shl     ; 110 03   9 shift left cx (cx = 4)')


def variants():
    """{variant: (genotype name, .tie text)} of the test variants."""
    anc = ancestor()
    assert anc.count(MOVII) == 1 and anc.count(HEAD80) == 1
    movix = anc.replace(MOVII, 'movix   ; 110 20  51')
    rndd = movix.replace(MOVDC, 'rndD    ; 110 21   8')
    lines = movix.split('\n')
    at = [i for i, ln in enumerate(lines) if ln.startswith(SETUP[0])]
    assert len(at) == 1
    i = at[0]
    assert all(lines[i + k].startswith(SETUP[k]) for k in range(len(SETUP)))
    lines[i:i + len(SETUP)] = SETUP0
    rndd0 = '\n'.join(lines).replace(HEAD80, HEAD81)
    return {'movix': ('0080aaa', movix), 'rndD': ('0080aaa', rndd),
            'rndD0': ('0081aaa', rndd0)}


def stream_first(seed):
    """The first value of the experiment stream of a run with SEED
    (SplitMix64, tierra/experiment.c)."""
    z = (((seed & 0xffffffff) ^ KEY) + GOLDEN) & M64
    z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & M64
    z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & M64
    return z ^ (z >> 31)
