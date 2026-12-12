"""S1a: the nnx network in Python, the ancestor 0113aaa and its maps
(docs/s1a-sketch.md).

The reference for tools/nnx-check and tools/nnx-scan: out() computes what
tierra/s1nn.c NnxOut computes, mask() what nnx writes as XOR value.

Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
all of it, under the terms of the Tierra license in tierra/license.h.
"""
import os
import re

import expkit
import wgen

BITS = 6
NIN, NH = 4, 4
NW = NIN * NH + NH + NH + 1          # 25
ZERO = 'not0'                        # the cell of weight 0 (0x02)
TEMPLATE = ['nop1', 'nop0', 'nop0', 'nop1']     # after nnx
MARKER = ['nop0', 'nop1', 'nop1', 'nop0']       # before the weights
S1, S2, T = 5, 5, 4                  # SA3 (tools/nnx-scan -C)
ANCESTOR = '0113aaa'
SIZE = 113


def enc(v, bits=BITS):
    """the signed value of cell value v"""
    m, h = 1 << bits, 1 << (bits - 1)
    return ((v - 2 - h) & (m - 1)) - h


def dec(w, bits=BITS):
    """the cell value of signed weight w"""
    m, h = 1 << bits, 1 << (bits - 1)
    return (w + h + 2 + h) & (m - 1)


def out(W, x, s1, s2, bits=BITS):
    """the output o for signed weights W (25) and signed inputs x (4)"""
    lo, hi = -(1 << (bits - 1)), (1 << (bits - 1)) - 1
    h = []
    for j in range(NH):
        a = W[NIN * NH + j] + sum(W[NIN * j + i] * x[i] for i in range(NIN))
        a >>= s1                        # Python >> is floor division
        h.append(min(hi, max(lo, a)))
    a = W[NW - 1] + sum(W[NIN * NH + NH + j] * h[j] for j in range(NH))
    return a >> s2


def mask(W, x, s1, s2, t, bits=BITS):
    """the XOR value nnx applies: 0 if |o| < t"""
    o = out(W, x, s1, s2, bits)
    return 0 if -t < o < t else o & ((1 << bits) - 1)


# ---- the maps and the ancestor ------------------------------------------

def opcode_map(sham, cost=1):
    """the S1a opcode.map: the S1 map with nnx at 0x20 in place of movix,
    flag N on nnx and rndD in the sham, nnx at COST work units"""
    src = os.path.join(expkit.ROOT, 'tierra/gb-SI1-%s64/opcode.map' %
                       ('sham' if sham else 'treat'))
    out_ = []
    for ln in open(src):
        if '"movix"' in ln:
            ln = ('    {0, %d, "nnx", nnx, pnnx, "ab", "%s"},  '
                  '/* "rr", template */\n' % (cost, 'N' if sham else ''))
        out_.append(ln)
    text = ''.join(out_)
    assert text.count('"nnx"') == 1 and '"movix"' not in text
    return text


def ancestor_code(weights=None):
    """the code of 0113aaa as (mnemonic, bits, comment): 0080aab with
    nnx and its template in place of movix, and the weight marker and
    25 weights between ret and the end template; WEIGHTS (25 signed
    values) default to zero"""
    code = wgen._code80()
    k = [i for i, c in enumerate(code) if c[0] == 'movix']
    assert len(k) == 1
    k = k[0]
    code[k:k + 1] = ([('nnx', '110', 'copy one cell through the network')] +
                     [(mn, '100' if mn == 'nop0' else '110',
                       'template of the weights') for mn in TEMPLATE])
    r = [i for i, c in enumerate(code) if c[0] == 'ret']
    assert len(r) == 1
    ws = weights or [0] * NW
    block = ([(mn, '100' if mn == 'nop0' else '110',
               'marker of the weights') for mn in MARKER] +
             [(ZERO if w == 0 else 'data%02x' % dec(w), '110',
               'weight %d' % i) for i, w in enumerate(ws)])
    code[r[0] + 1:r[0] + 1] = block
    assert len(code) == SIZE, len(code)
    return code


def _ops():
    """{mnemonic: opcode} of the S1a map, first slot of each name"""
    ops = wgen.opcodes(os.path.join(expkit.ROOT,
                                    'tierra/gb-SI1-treat64/opcode.map'))
    del ops['movix']
    ops['nnx'] = 0x20
    return ops


def tie(code, name, comment):
    """.tie text of genome NAME from CODE"""
    head, _ = wgen._base().split('\nCODE\n', 1)
    head = head.replace('genotype: 0080aab  genetic: 0,80',
                        'genotype: %s  genetic: 0,%d' % (name, len(code)))
    head = re.sub(r'(inst:)\s+\d+', r'\1 0', head)
    head = re.sub(r'(mov_daught:)\s+\d+', r'\1 %d' % len(code), head)
    head = head.split('; comments:')[0] + '; comments: ' + comment + '\n'
    ops = _ops()
    lines = []
    for k, (mn, bits, cm) in enumerate(code):
        if mn.startswith('data'):       # a raw cell value (GetAscGen)
            lines.append('%-8s; %s %s %3d %s' % ('data', bits, mn[4:], k, cm))
        else:
            lines.append('%-8s; %s %02x %3d %s' % (mn, bits, ops[mn], k, cm))
    return head + '\nCODE\n\ntrack 0:\n\n' + '\n'.join(lines) + '\n'


def ancestor():
    """(name, .tie text) of 0113aaa"""
    return ANCESTOR, tie(ancestor_code(), ANCESTOR,
                         'the S1a ancestor (docs/s1a-sketch.md, 3): 0080aab '
                         'with nnx in the copy loop and 25 zero weights '
                         'before the end template')
