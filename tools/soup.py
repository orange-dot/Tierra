# soup.py: run a fresh soup with chosen genotypes and count its cells at
# fixed instruction counts, for the experiment tools (tools/assay,
# tools/classify).
#
# The simulator starts paused (--observe-paused) and is stepped to every
# multiple of the census interval, then to the budget; at every pause the
# genotypes with a population are counted through the observer
# (tools/tobs.py). Every inoculated genotype names a side. A genotype that
# appears later belongs to the side of its parent, if its parent was
# seen; else it is "other". A label used again by a newer genotype (other
# origin) is attributed afresh.
#
# Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
# all of it, under the terms of the Tierra license in tierra/license.h.
import os
import shutil
import socket
import subprocess
import time

import expkit
import gbank
import tobs


def build_template(dest, genotypes, arg=gbank.ARG):
    """Assemble GENOTYPES, a list of (genebank directory, name), into a
    genebank in DEST, with the opcode map of the first. Returns
    ({name: genome hash}, {name: name in the soup}).

    Every genotype is renamed for the soup: the first of a size class to
    label aaa, the second to aab. Tierra V6.02 keeps the label of an
    injected genotype only below index 20 (a_num, rambank.c), and gives a
    genotype such as 0029adp a new label in a fresh soup; renamed, the
    census finds it under the name it was given. Fails when the maps
    differ, a name repeats, two genomes are equal or a genotype is
    missing."""
    names = [n for _, n in genotypes]
    if len(set(names)) != len(names):
        raise ValueError('a genotype name repeats: %s' % names)
    maps = {expkit.sha256(os.path.join(g, 'opcode.map')) for g, _ in genotypes}
    if len(maps) != 1:
        raise ValueError('the genebanks have different opcode maps')
    os.makedirs(dest)
    shutil.copy(os.path.join(genotypes[0][0], 'opcode.map'), dest)
    soupname, by_size, hashes = {}, {}, {}
    orig = os.path.join(dest, 'original')
    os.makedirs(orig)
    for g, n in genotypes:
        if not gbank.write_tie(g, n, orig, arg):
            raise ValueError('%s not found in %s' % (n, g))
        ties = by_size.setdefault(n[:4], [])
        new = n[:4] + gbank.label_of(len(ties))
        text = open(os.path.join(orig, n + '.tie')).read()
        text = text.replace('genotype: ' + n, 'genotype: ' + new, 1)
        open(os.path.join(dest, new + '.tie'), 'w').write(text)
        hashes[n] = gbank.parse_tie(text)['hash']
        soupname[n] = new
        ties.append(new + '.tie')
    for size, ties in by_size.items():
        subprocess.run([arg, 'c', size + '.gen'] + ties, cwd=dest,
                       check=True, stdout=subprocess.DEVNULL)
        shutil.copy(os.path.join(dest, size + '.gen'),
                    os.path.join(dest, size + 'gen.vir'))
    if len(set(hashes.values())) != len(hashes):
        raise ValueError('two genotypes have the same genome')
    return hashes, soupname


def soupsize_of(base):
    for ln in open(base):
        if ln.startswith('SoupSize = '):
            return int(ln.split()[2])
    raise ValueError('%s: no SoupSize' % base)


def inoculum(soupsize, counts, reverse=False, layout='cluster'):
    """Inoculation list for COUNTS, a list of one or two (name, cells).
    With two genotypes the first is spread evenly among the second
    (Bresenham steps). REVERSE turns the order round. LAYOUT 'cluster'
    (default) puts the cells next to each other from the middle of the
    soup, so that a parasite finds its host's templates within
    SearchLimit; 'spread' spaces them evenly around the soup."""
    counts = [(n, c) for n, c in counts if c > 0]
    if len(counts) == 1:
        order = [counts[0][0]] * counts[0][1]
    elif len(counts) == 2:
        (na, a), (nb, b) = counts
        n = a + b
        order = [na if (i + 1) * a // n > i * a // n else nb
                 for i in range(n)]
    else:
        raise ValueError('one or two genotypes, not %d' % len(counts))
    if reverse:
        order.reverse()
    if layout == 'cluster':
        if sum(int(x[:4]) for x in order) > soupsize // 2:
            raise ValueError('%d cells do not fit the soup' % len(order))
        return ['center'] + order
    if layout != 'spread':
        raise ValueError('layout %s' % layout)
    width = soupsize // len(order)
    out = []
    for name in order:
        if width < int(name[:4]):
            raise ValueError('%d cells do not fit the soup' % len(order))
        out += [name, 'space %d' % (width - int(name[:4]))]
    return out[:-1]


BIRTH_COLS = ('instexe', 'kind', 'psize', 'plabel', 'porigin', 'csize',
              'clabel', 'corigin', 'count', 'first')


def run(d, template, base, settings, inoc, sides, budget, interval,
        tierra=expkit.TIERRA, manifest=(), births=False, genomes=False,
        counters=False):
    """Run one soup in the new directory D (genebank from TEMPLATE, soup
    file BASE with SETTINGS, inoculation list INOC). SIDES maps each
    inoculated name to a side name. Writes D/census.tsv, D/samples.tsv
    and D/manifest; with BIRTHS also D/births.tsv: every birth and genotype
    change of the run, counted per census interval by kind, parent and
    child genotype (size, label, origin; '-' for an origin not known), the
    instexe column being the census that ends the interval, first the
    instruction of the first such event. With GENOMES also D/genomes.tsv:
    the genome (hex, one byte per instruction) of every genotype (size,
    label, origin) the first time a census sees it. With COUNTERS also
    D/exp.tsv: at every census the experiment's work units and use
    counters (OBS_REQ_EXP), cumulative: movix, movixnz and rndd; with
    COUNTERS 'nnx' also nnxown, nnxdau, nnxcell and nnxfree (S1a); with
    COUNTERS 'all' also every counter of world W and ecology E. Returns (exit status, last census
    as a dict or None, every census as a list of dicts)."""
    os.makedirs(d)
    shutil.copytree(template, os.path.join(d, 'gb'),
                    ignore=shutil.ignore_patterns('*.tie', 'original'))
    open(os.path.join(d, 'si'), 'w').write(
        expkit.make_si(base, settings, inoc))
    names = sorted(set(sides.values()))
    pinned = {(int(n[:4]), n[4:]): s for n, s in sides.items()}
    sock = tobs.sockpath(d)
    cmd = [tierra, 'si', '--observe-paused=' + sock]
    t0 = time.time()
    p = subprocess.Popen(cmd, cwd=d, stdin=subprocess.DEVNULL,
                         stdout=open(os.path.join(d, 'run.out'), 'w'),
                         stderr=subprocess.STDOUT,
                         env=dict(os.environ, HOSTNAME='localhost'))
    seen = {}            # (size, label) -> (origin, side)
    cols = (['instexe'] + ['lin_' + s for s in names] + ['other'] +
            ['exact_' + s for s in names] + ['mem_' + s for s in names] +
            ['mem_other', 'cells', 'genotypes'])
    census = open(os.path.join(d, 'census.tsv'), 'w')
    census.write('\t'.join(cols) + '\n')
    samples = open(os.path.join(d, 'samples.tsv'), 'w')
    samples.write('instexe\tsize\tlabel\tpop\tmem\torigin\tpsize\tplabel'
                  '\tside\n')
    gf = xf = None
    known = set()
    if genomes:
        gf = open(os.path.join(d, 'genomes.tsv'), 'w')
        gf.write('instexe\tsize\tlabel\torigin\tgenome\n')
    if counters:
        xf = open(os.path.join(d, 'exp.tsv'), 'w')
        xcols = None
    bf = None
    if births:
        bf = open(os.path.join(d, 'births.tsv'), 'w')
        bf.write('\t'.join(BIRTH_COLS) + '\n')
    allc = []
    end = 0
    k = 0
    try:
        c = tobs.Client(sock, timeout=120)
        if births:
            c.subscribe_births()
        while end < budget:
            k += 1
            target = min(k * interval, budget)
            if target <= end:
                continue
            end = c.step(target - end)
            _, gs = c.genotypes()
            # parents before children when both are new in this census
            gs.sort(key=lambda g: (g['origin'], g['size'], g['label']))
            row = dict.fromkeys(cols, 0)
            row['instexe'] = end
            for g in gs:
                key = (g['size'], g['label'])
                if key in pinned:
                    s = pinned[key]
                elif key in seen and seen[key][0] == g['origin']:
                    s = seen[key][1]
                else:
                    pk = (g['psize'], g['plabel'])
                    s = pinned.get(pk) or (seen[pk][1] if pk in seen
                                           else 'other')
                seen[key] = (g['origin'], s)
                row['lin_' + s if s != 'other' else 'other'] += g['pop']
                row['mem_' + s] += g['mem']
                if key in pinned:
                    row['exact_' + s] += g['pop']
                row['cells'] += g['pop']
                row['genotypes'] += 1
                samples.write('%d\t%d\t%s\t%d\t%d\t%d\t%d\t%s\t%s\n' % (
                    end, g['size'], g['label'], g['pop'], g['mem'],
                    g['origin'], g['psize'], g['plabel'], s))
            allc.append(row)
            census.write('\t'.join(str(row[x]) for x in cols) + '\n')
            census.flush()
            if gf:
                for g in gs:
                    key = (g['size'], g['label'], g['origin'])
                    if key in known:
                        continue
                    known.add(key)
                    gf.write('%d\t%d\t%s\t%d\t%s\n' % (
                        end, g['size'], g['label'], g['origin'],
                        c.genome(g['size'], g['label']).hex()))
            if xf:
                _, x = c.exp()
                if xcols is None:
                    # the S1 columns; with counters='all' then every
                    # counter of world W and ecology E
                    xcols = ['active', 'work', 'movix', 'movixnz', 'rndd']
                    if counters == 'nnx':   # S1a: where nnx read
                        xcols += ['nnxown', 'nnxdau', 'nnxcell', 'nnxfree']
                    if counters == 'all':
                        xcols += [k for k in tobs.EXP_NAMES
                                  if k in x and k not in xcols]
                    xf.write('\t'.join(['instexe'] + xcols) + '\n')
                xf.write('\t'.join(str(v) for v in
                                    [end] + [x[k] for k in xcols]) + '\n')
            if bf:
                agg = {}
                for e in c.take_births():
                    key = (e['kind'], e['psize'], e['plabel'], e['porigin'],
                           e['csize'], e['clabel'], e['corigin'])
                    if key in agg:
                        agg[key][0] += e['count']
                        agg[key][1] = min(agg[key][1], e['first'])
                    else:
                        agg[key] = [e['count'], e['first']]
                for key in sorted(agg, key=lambda x: (agg[x][1], str(x))):
                    bf.write('%d\t%s\t%d\t%s\t%s\t%d\t%s\t%s\t%d\t%d\n' % (
                        (end,) + key[:3] + ('-' if key[3] is None else key[3],)
                        + key[4:6] + ('-' if key[6] is None else key[6],)
                        + tuple(agg[key])))
        c.quit()
    except (tobs.Closed, tobs.ObsError, ConnectionError,
            FileNotFoundError, socket.timeout) as e:
        if not isinstance(e, tobs.Closed):
            open(os.path.join(d, 'client.err'), 'w').write(repr(e) + '\n')
    try:
        rc = p.wait(timeout=600)
    except subprocess.TimeoutExpired:
        p.kill()
        rc = p.wait()
    census.close()
    samples.close()
    for f in (bf, gf, xf):
        if f:
            f.close()
    last = allc[-1] if allc else None
    expkit.write_manifest(d, list(manifest) + [
        ('command', ' '.join(cmd)), ('exit status', rc),
        ('instexe start', 0), ('instexe end', last['instexe'] if last else 0),
        ('wall seconds', '%.1f' % (time.time() - t0)),
        ('si sha256', expkit.sha256(os.path.join(d, 'si')))],
        ['si', 'run.out', 'census.tsv', 'samples.tsv'] +
        (['births.tsv'] if births else []) +
        (['genomes.tsv'] if genomes else []) +
        (['exp.tsv'] if counters else []))
    return rc, last, allc
