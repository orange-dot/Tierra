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


# ---- the exhaustive analysis (tools/nnx-scan, tools/nnx-ends) ------------

def out_np(W, X, s1, s2):
    """o for weights W (25) on inputs X (n x 4, signed), as out()"""
    import numpy as np
    lo, hi = -(1 << (BITS - 1)), (1 << (BITS - 1)) - 1
    X = X.astype(np.int64)
    a = 0
    for j in range(NH):
        h = W[NIN * NH + j] + X @ np.array(W[NIN * j:NIN * j + NIN],
                                           dtype=np.int64)
        h = np.clip(np.floor_divide(h, 1 << s1), lo, hi)
        a = a + W[NIN * NH + NH + j] * h
    return np.floor_divide(a + W[NW - 1], 1 << s2)


def masks_np(W, X, s1, s2, t):
    import numpy as np
    o = out_np(W, X, s1, s2)
    return np.where(np.abs(o) < t, 0, o & ((1 << BITS) - 1))


def weights_of(g):
    """the signed weights nnx finds inside genome g (cell values): the
    complement of the template after its first nnx (0x20), the nearest
    match forward, else backward, then 25 cells, all inside g; None if
    they do not lie inside g"""
    g = list(g)
    if 0x20 not in g:
        return None
    k = g.index(0x20)
    t = []
    while k + 1 + len(t) < len(g) and g[k + 1 + len(t)] in (0, 1):
        t.append(g[k + 1 + len(t)])
    if not t:
        return None
    c = bytes(1 - v for v in t)
    fwd = bytes(g).find(c, k + 1 + len(t))
    back = bytes(g).rfind(c, 0, k)
    w = fwd if fwd >= 0 else back
    if w < 0 or w + len(c) + NW > len(g):
        return None
    return [enc(v) for v in g[w + len(c):w + len(c) + NW]]


def contexts(g):
    """the inputs of the copies of cells 2 .. size-2 of genome g"""
    import numpy as np
    x = [enc(v) for v in g]
    return np.array([x[k - 2:k + 2] for k in range(2, len(g) - 1)])


def analyse(W, g, s1=None, s2=None, t=None):
    """the exhaustive analysis of weights W over all 2^24 inputs, and of
    genome g's own copy contexts: dict with changed (share of inputs),
    masks (distinct non-zero masks), kind, own (changed contexts) and
    contexts (their number)"""
    import numpy as np
    s1, s2, t = (S1 if s1 is None else s1, S2 if s2 is None else s2,
                 T if t is None else t)
    n, changed, seen, step = 1 << 24, 0, set(), 1 << 20
    for lo in range(0, n, step):
        i = np.arange(lo, lo + step, dtype=np.int64)
        X = np.stack([((i >> (6 * (3 - c))) & 63) - 32 for c in range(4)],
                     axis=1)
        m = masks_np(W, X, s1, s2, t)
        changed += int(np.count_nonzero(m))
        seen.update(np.unique(m[m != 0]).tolist())
    own = masks_np(W, contexts(g), s1, s2, t)
    kind = ('identity' if not changed else
            'constant mask' if changed == n and len(seen) == 1 else
            'context-dependent')
    return {'changed': changed / n, 'masks': len(seen), 'kind': kind,
            'own': int(np.count_nonzero(own)), 'contexts': len(own)}

