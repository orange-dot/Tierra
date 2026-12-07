# gbank.py: read a run's genebank directory for the experiment tools.
#
# A genebank directory (a run's gb/) holds one archive per size class,
# NNNN.gen for genotypes saved permanently and NNNN.tmp for those saved
# while the run went on. Archives are read with `arg x` on copies in a
# temporary directory, never in the run's directory. Every genotype gives a
# record with the fields of its .tie header and its opcodes.
#
# Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
# all of it, under the terms of the Tierra license in tierra/license.h.
import hashlib
import os
import re
import shutil
import subprocess
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.realpath(__file__)))
ARG = os.path.join(ROOT, 'build/meson-release/tierra/arg')

NAME = re.compile(r'\d{4}[a-z]{3}')
CODE = re.compile(r'^(\S+)\s*;\s*[0-9a-fA-F]+\s+([0-9a-fA-F]+)\s+\d+')


def _int(s):
    return int(s.strip())


def parse_tie(text):
    """The fields of one disassembled genotype (`arg x` output)."""
    r = {'ops': bytearray(), 'mnemonics': []}
    code = False
    for line in text.splitlines():
        if line.startswith('CODE'):
            code = True
            continue
        if code:
            m = CODE.match(line)
            if m:
                r['ops'].append(int(m.group(2), 16) & 0xff)
                r['mnemonics'].append(m.group(1))
            continue
        m = re.match(r'genotype: (\S+)\s+genetic: \S+\s+parent genotype: (\S+)',
                     line)
        if m:
            r['name'], r['parent'] = m.group(1), m.group(2)
        for d in ('1st', '2nd'):
            m = re.match(d + r'_daughter_a:\s+inst:\s+(\d+)\s+instP:\s+(\d+)',
                         line)
            if m:
                r[d + '_inst'] = int(m.group(1))
            m = re.match(d + r'_daughter_b:\s+flags:\s+(\d+)\s+mov_daught:'
                         r'\s+(\d+)\s+breed_true:\s+(\d+)', line)
            if m:
                r[d + '_flags'] = int(m.group(1))
                r[d + '_mov'] = int(m.group(2))
                r[d + '_true'] = int(m.group(3))
        m = re.match(r'Origin: InstExe: (\d+),(\d+)', line)
        if m:
            r['origin'] = int(m.group(1)) * 1000000 + int(m.group(2))
        m = re.match(r'MaxPropPop: (\S+)\s+MaxPropInst: (\S+)\s+MaxPop: (\d+)',
                     line)
        if m:
            r['maxproppop'] = float(m.group(1))
            r['maxpropinst'] = float(m.group(2))
            r['maxpop'] = int(m.group(3))
    r['ops'] = bytes(r['ops'])
    r['size'] = len(r['ops'])
    r['hash'] = hashlib.sha256(r['ops']).hexdigest()[:16]
    return r


def read_bank(gb, arg=ARG):
    """{name: record} for every genotype in the genebank directory GB.

    A name in both a .gen and a .tmp archive is read from the .gen
    archive; record['conflict'] is set when the two disagree in content.
    record['source'] names the archive."""
    out = {}
    with tempfile.TemporaryDirectory(prefix='gbank-') as tmp:
        files = sorted(f for f in os.listdir(gb)
                       if re.fullmatch(r'\d{4}\.(gen|tmp)', f))
        # .tmp first, so that .gen records replace them
        files.sort(key=lambda f: (f.endswith('.gen'), f))
        for f in files:
            d = os.path.join(tmp, f)
            os.mkdir(d)
            shutil.copy(os.path.join(gb, f), d)
            if os.path.exists(os.path.join(gb, 'opcode.map')):
                shutil.copy(os.path.join(gb, 'opcode.map'), d)
            subprocess.run([arg, 'x', f], cwd=d, stdout=subprocess.DEVNULL,
                           stderr=subprocess.DEVNULL, check=False)
            for g in sorted(os.listdir(d)):
                if not NAME.fullmatch(g):
                    continue
                r = parse_tie(open(os.path.join(d, g),
                                   errors='replace').read())
                if not r.get('name') or not r['ops']:
                    continue
                r['source'] = f
                prev = out.get(r['name'])
                if prev is not None and prev['hash'] != r['hash']:
                    r['conflict'] = prev['source']
                out[r['name']] = r
    return out


def label_of(i):
    """The three-letter label of index I: 0 aaa, 1 aab, 26 aba."""
    return ''.join(chr(ord('a') + (i // 26 ** k) % 26) for k in (2, 1, 0))


def write_tie(gb_from, name, dest, arg=ARG):
    """Disassemble genotype NAME of genebank GB_FROM into DEST/NAME.tie."""
    with tempfile.TemporaryDirectory(prefix='gbank-') as tmp:
        for ext in ('gen', 'tmp'):
            f = '%s.%s' % (name[:4], ext)
            src = os.path.join(gb_from, f)
            if not os.path.exists(src):
                continue
            shutil.copy(src, tmp)
            shutil.copy(os.path.join(gb_from, 'opcode.map'), tmp)
            subprocess.run([arg, 'x', f, name[4:]], cwd=tmp,
                           stdout=subprocess.DEVNULL,
                           stderr=subprocess.DEVNULL, check=False)
            p = os.path.join(tmp, name)
            if os.path.exists(p):
                shutil.copy(p, os.path.join(dest, name + '.tie'))
                return True
    return False
