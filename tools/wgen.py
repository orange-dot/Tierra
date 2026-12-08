"""World W genomes: the ancestor 0120aaa and the test variants of
tools/w-check (docs/world-sketch.md, sections 3, 12, 14).

The ancestor is the S1 ancestor 0080aab with 40 nopX between the copy
procedure's ret and the end template: never executed, copied with the
genome. A test variant runs a task routine once per reproduction cycle,
right after the reproduction-loop template:

    pushA pushB pushC  <routine>  out  zero movDC  popC popB popA

and drops as many nopX from the filler, so that it keeps the size 120.
`zero movDC` puts dx back to 0, which movix in the copy loop needs to
copy faithfully. The routines use only inp (into bx), nand (cx = ~(ax & bx)),
the stack and dx, and leave the result in cx.

Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
all of it, under the terms of the Tierra license in tierra/license.h.
"""
import os
import re

import expkit

FILLER = 40
SIZE = 120
ANCESTOR = '0120aaa'

# task routines, result in cx; x is the first input read, y the second.
# movBA is bx = ax (as in 0080aab), so ax = bx goes through the stack.
_A_B = ['pushB', 'popA']                            # ax = bx
_NOT = ['inp'] + _A_B + ['nand']
_NAND = ['inp'] + _A_B + ['inp', 'nand']
_INV = ['pushC', 'pushC', 'popA', 'popB', 'nand']    # cx = ~cx
_OR = (['inp'] + _A_B + ['nand', 'pushC',             # push ~x
        'inp'] + _A_B + ['nand', 'pushC',             # push ~y
        'popB', 'popA', 'nand'])                      # ~(~x & ~y)
_XOR = ['inp', 'pushB', 'pushB', 'popA',              # ax = x, stack x
        'inp', 'pushB', 'nand',                       # n = ~(x & y), stack x y
        'popB', 'pushC', 'pushC', 'popA', 'nand',     # cx = ~(n & y)
        'movDC',                                      # dx = ~(n & y)
        'popA', 'popB', 'nand',                       # cx = ~(n & x)
        'pushC', 'popA', 'pushD', 'popB', 'nand']     # ~(cx & dx)
ROUTINES = {
    'NOT': _NOT,
    'NAND': _NAND,
    'AND': _NAND + _INV,
    'ORN': ['inp'] + _A_B + ['nand', 'pushC', 'popA', 'inp', 'nand'],
    'OR': _OR,
    'ANDN': ['inp', 'pushB', 'inp'] + _A_B + ['nand', 'pushC', 'popB',
                                              'popA', 'nand'] + _INV,
    'NOR': _OR + _INV,
    'XOR': _XOR,
    'EQU': _XOR + _INV,
}
TASKS = ('NOT', 'NAND', 'AND', 'ORN', 'OR', 'ANDN', 'NOR', 'XOR', 'EQU')
# routines that must not be credited: an echo of an input, and (with
# WorldOutMax = 2) a NOT after two echoes
EXTRA = {
    'ECHO': ['inp', 'pushB', 'popC'],
    'LIMIT': ['inp', 'pushB', 'popC', 'out', 'inp', 'pushB', 'popC', 'out',
              'inp', 'pushB', 'popA', 'nand'],
}
LABELS = {name: 'a' + chr(ord('b') + k) + 'a'
          for k, name in enumerate(TASKS + tuple(EXTRA))}

LINE = re.compile(r'^(\S+)\s*;\s*(\d{3})\s+([0-9a-f]{2})\s+(\d+)\s?(.*)$')


def opcodes(mapfile):
    """{mnemonic: opcode} from an opcode.map, first slot of each name."""
    ops = {}
    k = 0
    for ln in open(mapfile):
        m = re.search(r'\{\s*\d+,\s*\d+,\s*"([^"]+)"', ln)
        if m:
            ops.setdefault(m.group(1), k)
            k += 1
    return ops


def _base():
    return open(os.path.join(expkit.ROOT,
                             'tierra/gb-SI1-treat64/0080aab.tie')).read()


def _build(code, name, comment):
    """.tie text of genome NAME from CODE, a list of (mnemonic, bits,
    comment), with the header of 0080aab."""
    ops = opcodes(os.path.join(expkit.ROOT, 'tierra/gb-W/opcode.map'))
    head, body = _base().split('\nCODE\n', 1)
    head = head.replace('genotype: 0080aab  genetic: 0,80',
                        'genotype: %s  genetic: 0,%d' % (name, len(code)))
    head = re.sub(r'(inst:)\s+\d+', r'\1 0', head)
    head = head.split('; comments:')[0] + '; comments: ' + comment + '\n'
    out = []
    for k, (mn, bits, cm) in enumerate(code):
        out.append('%-8s; %s %02x %3d %s' % (mn, bits, ops[mn], k, cm))
    return head + '\nCODE\n\ntrack 0:\n\n' + '\n'.join(out) + '\n'


def _code80():
    lines = _base().split('\nCODE\n', 1)[1].split('\n')
    code = []
    for ln in lines:
        m = LINE.match(ln)
        if m:
            code.append((m.group(1), m.group(2), m.group(5)))
    assert len(code) == 80, len(code)
    return code


def ancestor():
    """(name, .tie text) of the world W ancestor."""
    code = _build_ancestor_code()
    assert len(code) == SIZE
    return ANCESTOR, _build(code, ANCESTOR,
                            'the world W ancestor (docs/world-sketch.md, '
                            '12): 0080aab with 40 nopX before the end '
                            'template')


def variant(task):
    """(name, .tie text) of the test variant that runs routine TASK (a
    key of ROUTINES or EXTRA) once per reproduction cycle."""
    routine = ROUTINES.get(task) or EXTRA[task]
    block = (['pushA', 'pushB', 'pushC'] + routine + ['out', 'zero', 'movDC',
                                                      'popC', 'popB', 'popA'])
    code = _build_ancestor_code()
    loop = [k for k in range(len(code) - 4)
            if [c[0] for c in code[k:k + 4]] == ['nop1', 'nop1', 'nop0',
                                                  'nop1']
            and code[k + 4][0] == 'mal']
    assert len(loop) == 1
    k = loop[0] + 4
    code[k:k] = [(mn, '110', 'world W test: %s' % task) for mn in block]
    for _ in block:
        code.remove(('nopX', '110', 'filler (world W), never executed'))
    assert len(code) == SIZE
    name = '%04d%s' % (SIZE, LABELS[task])
    return name, _build(code, name, 'world W test variant (tools/w-check): '
                        '%s once per reproduction cycle' % task)


def _build_ancestor_code():
    code = _code80()
    at = [i for i, c in enumerate(code) if c[0] == 'ret']
    assert len(at) == 1
    k = at[0] + 1
    code[k:k] = [('nopX', '110', 'filler (world W), never executed')] * FILLER
    return code
