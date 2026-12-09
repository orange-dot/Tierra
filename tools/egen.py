"""Ecology E genomes for tools/e-check and tools/compare-exp
(docs/ecology-sketch.md, section 16), built on the world W ancestor
0120aaa of tools/wgen.py. Every genome keeps the size 120: inserted code
replaces nopX filler.

Threads (step E2). The branch block

    split  pushC  pushD popC  ifz  jmpo 0110  <CPU 1 code>  1001  <CPU 0>

splits the cell: CPU 0 keeps dx = 0 (movix needs it), the new CPU 1 gets
dx = 1. Both save cx; ifz lets CPU 0 (cx = dx = 0) take jmpo to the
template 1001, while CPU 1 skips it and runs its own code, which ends in
join (or loops for ever). CPU 0 then restores cx with popC. Templates
0110/1001 and 0111/1000 are not used by the ancestor.

  thread-copy   after 0082aaa (gb8): split before the call of the copy
                procedure, join before divide; each CPU copies half of
                the genome with movii (CPU 1 moves ax and bx by half)
  thread-task   at the reproduction loop CPU 1 runs the XOR routine, out,
                join
  thread-max    CPU 1 runs split x4 and join; CPU 0 counts the cycle with
                one inp
  thread-share  both CPUs inp and out once a cycle (echoes, no credit)
  thread-idle   in the prologue CPU 1 loops for ever
  thread-quit   the same, but CPU 1 joins at once (the control)

Colonies (step E3). divc copies the mother's registers into the
daughter, so dx carries a role: right after the beginning marker

    pushD popC  ifz  jmpo 0110  <role 1>  1001  <role 0>

sends a cell with dx = 0 (the inoculated founder) to the role 0 code.
The copy loop uses movii, which does not need dx = 0.

  col-grow      0120aaa with divc for divide: colonies grow to
                ColonyMax, then daughters are free
  col-role      role 0 does NOT once, role 1 NAND, at birth; dx is kept
                for life (no movDC) and flipped before each divc, so the
                daughters alternate roles
  col-idle      role 1 loops for ever; the mother sets dx = 1 before divc:
                a founder that reproduces for ever, idle members
  col-quit      the same, but the founder loops for ever too after its
                first divc: a colony of two that never reproduces again

Artifacts (step E4). The library is the 12 instructions

    nopX  1000  inp pushB popA inp nand  out  ret

(the NAND routine after the template 1000). The librarian keeps it
encoded, each opcode XOR 1, after the locator 0110, so that no living
cell holds the template 1000 or the routine: the artifact is the only
copy a borrower can call (and, once reaped, its dead code). Once per life,
before the ancestor's prologue:

    adrf 1001  pushA  zero not0 movDC  shl not0 shl shl  mal  popB
    call 0011  lay

finds the encoded library, sets dx = 1 and cx = 12, allocates a block and
copies the library into it with the ancestor's copy procedure, whose
movix XORs each opcode with dx and so decodes it; lay turns the block
into an artifact. The prologue then sets dx = 0 again.

  art-lib       the librarian
  art-scribe    the librarian, with movii after lay: it tries to write its
                artifact (ax still holds its address)
  art-borrow    0120aaa that calls the template 1000 once a cycle (pushA
                pushB pushC call 0111 popC popB popA, at the reproduction
                loop): NAND is credited only from an artifact or its dead
                code

Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
all of it, under the terms of the Tierra license in tierra/license.h.
"""
import os
import re

import expkit
import wgen

SIZE = wgen.SIZE
FILL = ('nopX', '110', 'filler (world W), never executed')

BR_JUMP = ['nop0', 'nop1', 'nop1', 'nop0']       # after jmpo
BR_HERE = ['nop1', 'nop0', 'nop0', 'nop1']       # its target
LOOP_HERE = ['nop1', 'nop0', 'nop0', 'nop0']     # a loop's top
LOOP_JUMP = ['nop0', 'nop1', 'nop1', 'nop1']     # after jmpb

LABELS = {'thread-copy': 'eaa', 'thread-task': 'eba', 'thread-max': 'eca',
          'thread-share': 'eda', 'thread-idle': 'eea',
          'thread-quit': 'efa', 'col-grow': 'gaa', 'col-role': 'gba',
          'col-idle': 'gca', 'col-quit': 'gda', 'art-lib': 'haa',
          'art-scribe': 'hba', 'art-borrow': 'hca', 'take-donor': 'iaa',
          'take-copy': 'iba', 'take-wild': 'ica', 'take-short': 'ida',
          'take-short-ctl': 'iea', 'thread-take': 'ifa',
          'try-blocked': 'kaa', 'try-limit': 'kba', 'try-tester': 'kca',
          'try-decoy': 'kda'}
TRY_TASKS = wgen.TASKS + ('ECHO',)
LABELS.update({'try-' + t: 'j' + chr(ord('a') + k) + 'a'
               for k, t in enumerate(TRY_TASKS)})
END_JUMP = ['nop0', 'nop1', 'nop1', 'nop1']      # a second branch: jump
END_HERE = ['nop1', 'nop0', 'nop0', 'nop0']      # its target

LIB_HERE = ['nop0', 'nop1', 'nop1', 'nop0']      # the librarian's locator
LIB_FIND = ['nop1', 'nop0', 'nop0', 'nop1']      # after adrf
ART_HERE = ['nop1', 'nop0', 'nop0', 'nop0']      # the artifact's entry
ART_CALL = ['nop0', 'nop1', 'nop1', 'nop1']      # after the borrower's call
LIBRARY = ['nopX'] + ART_HERE + ['inp', 'pushB', 'popA', 'inp', 'nand',
                                 'out', 'ret']
TAKE_T = ['nop0', 'nop1', 'nop1', 'nop1']        # after take: finds 1000
LAND_HERE = ['nop0', 'nop1', 'nop1', 'nop0', 'nop1']   # the taker's landing
LAND_FIND = ['nop1', 'nop0', 'nop0', 'nop1', 'nop0']   # after adrb
TRY_T = TAKE_T                                   # after try: finds 1000
SKIP_JUMP = ['nop0', 'nop1', 'nop0', 'nop1', 'nop1']   # a jump past code
SKIP_HERE = ['nop1', 'nop0', 'nop1', 'nop0', 'nop0']   # its target
SPIN_JUMP = ['nop0', 'nop0', 'nop1', 'nop1', 'nop0']   # a second loop
SPIN_HERE = ['nop1', 'nop1', 'nop0', 'nop0', 'nop1']   # its top
# every instruction a trial blocks, as the tried code of try-blocked
# (one nop after take and try, as their template); inp and out run in
# the sandbox and must leave the input pointer and the budget alone
BLOCKED = ['movii', 'movix', 'take', 'nop1', 'mal', 'divide', 'divc',
           'lay', 'split', 'join', 'rndD', 'try', 'nop1', 'inp', 'out']


def branch(cpu1, cpu0=()):
    """The branch block: CPU 1 runs CPU1 (which must end in join or loop),
    CPU 0 runs CPU0 after the target, then restores cx."""
    return (['split', 'pushC', 'pushD', 'popC', 'ifz', 'jmpo'] + BR_JUMP +
            list(cpu1) + BR_HERE + list(cpu0) + ['popC'])


def _find(code, seq):
    names = [c[0] for c in code]
    at = [k for k in range(len(names) - len(seq) + 1)
          if names[k:k + len(seq)] == list(seq)]
    assert len(at) == 1, (seq, at)
    return at[0]


def _insert(code, k, block, why):
    code[k:k] = [(mn, '110', why) for mn in block]
    for _ in block:
        code.remove(FILL)


def _at_loop(code, block, why):
    """BLOCK right after the reproduction-loop template, before mal."""
    _insert(code, _find(code, ['nop1', 'nop1', 'nop0', 'nop1', 'mal']) + 4,
            block, why)


def _build(code, name, comment):
    ops = wgen.opcodes(os.path.join(expkit.ROOT, 'tierra/gb-E/opcode.map'))
    head = wgen._base().split('\nCODE\n', 1)[0]
    head = head.replace('genotype: 0080aab  genetic: 0,80',
                        'genotype: %s  genetic: 0,%d' % (name, len(code)))
    head = re.sub(r'(inst:)\s+\d+', r'\1 0', head)
    head = head.split('; comments:')[0] + '; comments: ' + comment + '\n'
    out = ['%-8s; %s %02x %3d %s' % (mn, bits, ops[mn], k, cm)
           for k, (mn, bits, cm) in enumerate(code)]
    return head + '\nCODE\n\ntrack 0:\n\n' + '\n'.join(out) + '\n'


def _thread_copy(code):
    why = 'two-thread copy (after 0082aaa)'
    k = _find(code, ['call', 'nop0', 'nop0', 'nop1', 'nop1', 'divide'])
    _insert(code, k + 5, ['join'], why)
    _insert(code, k, ['split'], why)
    # CPU 1 (dx = 1) moves ax and bx on by half; both copy half
    cpu1 = ['popC', 'pushC',               # cx = half
            'pushA', 'pushB', 'popA',      # ax = mother
            'pushC', 'popB',               # bx = half
            'add',                         # cx = mother + half
            'popA', 'pushC',               # ax = daughter; stack: new mother
            'add',                         # cx = daughter + half
            'pushC', 'popA', 'popB']       # ax, bx moved on
    block = (['shr', 'pushC', 'pushD', 'popC', 'ifz', 'jmpo'] + BR_JUMP +
             cpu1 + BR_HERE + ['popC'])
    k = _find(code, ['pushA', 'pushB', 'pushC', 'nop1', 'nop0', 'nop1',
                     'nop0'])
    _insert(code, k + 3, block, why)
    k = [i for i, c in enumerate(code) if c[0] == 'movix']
    assert len(k) == 1
    code[k[0]] = ('movii', '110', 'copy [bx] to [ax] (any dx)')


def _thread_idle(code, quit):
    why = 'thread-quit: CPU 1 joins' if quit else 'thread-idle: CPU 1 loops'
    # nopX keeps the loop's templates apart from the branch's: a template
    # is every nop0/nop1 in a row
    cpu1 = ['join'] if quit else (['nopX'] + LOOP_HERE + ['jmpb'] +
                                  LOOP_JUMP + ['nopX'])
    k = _find(code, ['zero', 'movDC', 'not0'])
    _insert(code, k + 2, branch(cpu1), why)


def _one(code, mn):
    k = [i for i, c in enumerate(code) if c[0] == mn]
    assert len(k) == 1, (mn, k)
    return k[0]


def _colony(code, kind):
    why = 'colony test: ' + kind
    code[_one(code, 'movix')] = ('movii', '110', 'copy [bx] to [ax] (any dx)')
    code[_one(code, 'divide')] = ('divc', '110',
                                  'divide, the daughter joins the colony')
    if kind == 'col-grow':
        return
    idle = ['nopX'] + LOOP_HERE + ['jmpb'] + LOOP_JUMP + ['nopX']
    if kind == 'col-role':
        role1 = (wgen.ROUTINES['NAND'] + ['out', 'jmpo'] + END_JUMP +
                 ['nopX'])
        role0 = wgen.ROUTINES['NOT'] + ['out'] + END_HERE
        before = ['pushC', 'pushD', 'popC', 'not0', 'movDC', 'popC']
        after = []
        del code[_one(code, 'movDC')]       # dx keeps the role for life
        code.insert(_one(code, 'ret') + 1, FILL)
    else:
        role1, role0 = idle, []
        before = ['pushC', 'zero', 'not0', 'movDC', 'popC']   # dx = 1
        after = ['jmpb'] + LOOP_JUMP if kind == 'col-quit' else []
    k = _one(code, 'divc')
    _insert(code, k + 1, after, why)
    _insert(code, k, before, why)
    k = _find(code, ['zero', 'not0'] if kind == 'col-role' else
              ['zero', 'movDC', 'not0'])
    _insert(code, k, ['pushD', 'popC', 'ifz', 'jmpo'] + BR_JUMP + role1 +
            BR_HERE + role0, why)


def _slots():
    """The mnemonic of every opcode of gb-E, by opcode."""
    out = []
    for ln in open(os.path.join(expkit.ROOT, 'tierra/gb-E/opcode.map')):
        m = re.search(r'\{\s*\d+,\s*\d+,\s*"([^"]+)"', ln)
        if m:
            out.append(m.group(1))
    return out


def library():
    """The opcodes of the library, as an artifact holds it."""
    s = _slots()
    return bytes(s.index(mn) for mn in LIBRARY)


def _encoded():
    """The library with each opcode XOR 1, as mnemonics (each the first
    slot of its name, checked)."""
    s = _slots()
    out = []
    for mn in LIBRARY:
        e = s[s.index(mn) ^ 1]
        assert s.index(e) == s.index(mn) ^ 1, (mn, e)
        out.append(e)
    return out


def _art(code, kind):
    why = 'artifact test: ' + kind
    if kind == 'art-borrow':
        _at_loop(code, ['pushA', 'pushB', 'pushC', 'call'] + ART_CALL +
                 ['popC', 'popB', 'popA'], why)
        return
    _insert(code, _one(code, 'ret') + 1, LIB_HERE + _encoded(),
            'the library, each opcode XOR 1')
    block = (['adrf'] + LIB_FIND + ['pushA', 'zero', 'not0', 'movDC', 'shl',
                                    'not0', 'shl', 'shl', 'mal', 'popB',
                                    'call', 'nop0', 'nop0', 'nop1', 'nop1',
                                    'lay'])
    if kind == 'art-scribe':
        block.append('movii')
    _insert(code, _find(code, ['zero', 'movDC', 'not0']), block, why)


def _cx(k):
    """Instructions that set cx = K (zero, then not0 and shl by bits)."""
    out = ['zero']
    for i, b in enumerate(bin(k)[2:]):
        if i:
            out.append('shl')
        if b == '1':
            out.append('not0')
    return out


def _take(code, kind):
    why = 'take test: ' + kind
    if kind == 'take-donor':
        _insert(code, _one(code, 'ret') + 1, LIBRARY,
                'the library (never called)')
        return
    call = _find(code, ['call', 'nop0', 'nop0', 'nop1', 'nop1', 'divide'])
    if kind == 'take-copy':
        # after the copy: take the 6 instructions after a 1000 elsewhere
        # into the daughter's landing, the slots after 01101 near her
        # beginning, which she runs once in her prologue
        _insert(code, call + 5,
                ['pushC', 'pushB', 'pushA', 'adrb'] + LAND_FIND +
                ['pushB', 'popC', 'subAAC', 'popB', 'add', 'pushC', 'popA'] +
                _cx(6) + ['take'] + TAKE_T + ['popB', 'popC'], why)
        _insert(code, _find(code, ['zero', 'movDC', 'not0']),
                ['nopX'] + LAND_HERE + ['nopX'] * 6, 'the landing')
    elif kind == 'take-wild':
        # before mal: take 6 to 64 slots before the cell
        _at_loop(code, ['pushC', 'pushB', 'pushB', 'popA'] + _cx(64) +
                 ['subAAC'] + _cx(6) + ['take'] + TAKE_T + ['popB', 'popC'],
                 why)
    elif kind in ('take-short', 'take-short-ctl'):
        # movix copies size - k, take the last k after a 1000 elsewhere
        # (TakeMax = k; cx is the address there, larger than k)
        k = 40 if kind == 'take-short' else 28
        _insert(code, call + 5, ['pushB', 'pushC', 'popB', 'add', 'pushC',
                                 'popA', 'take'] + TAKE_T + ['popB', 'popC'],
                why)
        _insert(code, call, ['pushA', 'pushC', 'popA'] + _cx(k) +
                ['subAAC', 'pushA', 'popC', 'popA'], why)
        _insert(code, _one(code, 'mal'), ['pushC'], why)
        _insert(code, _one(code, 'ret') + 1, ['nopX'] + ART_HERE,
                'a 1000 for the other takers')
    elif kind == 'thread-take':
        # CPU 1 takes TakeMax instructions after the 1000 of a sibling
        # into the start of its own genome, for ever (the sham: nothing
        # is written); ax = bx = the start here
        cpu1 = (_cx(32) + ['nopX'] + LOOP_HERE + ['pushA', 'take'] +
                LOOP_JUMP + ['popA', 'jmpb'] + LOOP_JUMP + ['nopX'])
        _insert(code, _one(code, 'movBA') + 1, branch(cpu1), why)
    else:
        raise KeyError(kind)


def _try(code, kind):
    why = 'try test: ' + kind
    if kind[4:] in TRY_TASKS:
        # the routine after a 1000, never run; at the loop: try it
        routine = (wgen.ROUTINES.get(kind[4:]) or
                   wgen.EXTRA[kind[4:]]) + ['out', 'ret']
        _insert(code, _one(code, 'ret') + 1, ['nopX'] + ART_HERE + routine,
                'the routine, only tried')
        _at_loop(code, ['pushC', 'try'] + TRY_T + ['popC'], why)
    elif kind == 'try-decoy':
        # an echo after a 1000: its trials give 0
        _insert(code, _one(code, 'ret') + 1, ['nopX'] + ART_HERE +
                wgen.EXTRA['ECHO'] + ['out', 'ret'], 'an echo, never run')
    elif kind in ('try-blocked', 'try-limit'):
        # one cell that never reproduces: from the prologue it tries the
        # code after its own 1000 for ever
        tried = (BLOCKED + ['ret'] if kind == 'try-blocked' else
                 ['nopX'] + SPIN_HERE + ['jmpb'] + SPIN_JUMP + ['nopX'])
        _insert(code, _one(code, 'ret') + 1, ['nopX'] + ART_HERE + tried,
                'the tried code')
        _insert(code, _find(code, ['zero', 'movDC', 'not0']),
                ['nopX'] + SKIP_HERE + ['try'] + TRY_T + ['jmpb'] +
                SKIP_JUMP + ['nopX'], why)
    elif kind == 'try-tester':
        # at the loop: try the 1000 nearest; only when the mask is not 0
        # (ifz runs jmpo when cx = 0), take 6 after it to 32 slots before
        # the cell. The jump uses the branch templates (no branch here);
        # nopX keeps take's template apart from the jump's target, whose
        # nops would otherwise make one run with a 1100 in it, which the
        # copy procedure's call 0011 then finds
        _at_loop(code, ['pushC', 'pushB', 'pushB', 'popA'] + _cx(32) +
                 ['subAAC', 'try'] + TRY_T + ['ifz', 'jmpo'] + BR_JUMP +
                 _cx(6) + ['take'] + TAKE_T + ['nopX'] + BR_HERE +
                 ['popB', 'popC'], why)
    else:
        raise KeyError(kind)


def _runs(code):
    """Every run of nop0/nop1 in CODE, as a string of bits."""
    out, cur = [], ''
    for mn, _, _ in code + [('end', '', '')]:
        if mn in ('nop0', 'nop1'):
            cur += mn[3]
        elif cur:
            out.append(cur)
            cur = ''
    return out


def genome(kind):
    """(name, .tie text) of the ecology E test genome KIND."""
    code = wgen._build_ancestor_code()
    if kind == 'thread-copy':
        _thread_copy(code)
    elif kind == 'thread-task':
        _at_loop(code, branch(wgen.ROUTINES['XOR'] + ['out', 'join']),
                 'thread-task: CPU 1 computes XOR')
    elif kind == 'thread-max':
        _at_loop(code, branch(['split'] * 4 + ['join'],
                              ['pushB', 'inp', 'popB']),
                 'thread-max: CPU 1 splits four times')
    elif kind == 'thread-share':
        echo = ['inp', 'pushB', 'popC', 'out']
        _at_loop(code, branch(echo + ['join'], ['pushB'] + echo + ['popB']),
                 'thread-share: each CPU inp and out once')
    elif kind in ('thread-idle', 'thread-quit'):
        _thread_idle(code, kind == 'thread-quit')
    elif kind.startswith('col-'):
        _colony(code, kind)
    elif kind.startswith('take-') or kind == 'thread-take':
        _take(code, kind)
    elif kind.startswith('try-'):
        _try(code, kind)
    elif kind.startswith('art-'):
        _art(code, kind)
        # no living cell holds the artifact's entry template
        assert not any('1000' in r for r in _runs(code)), kind
    else:
        raise KeyError(kind)
    assert len(code) == SIZE, (kind, len(code))
    name = '%04d%s' % (SIZE, LABELS[kind])
    return name, _build(code, name, 'ecology E test genome (tools/e-check): '
                        + kind)


KINDS = tuple(LABELS)
