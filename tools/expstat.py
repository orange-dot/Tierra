# expstat.py: the statistics and assay rules of the experiment reports
# (tools/s0-report, tools/s1-report), as the pre-registrations state them:
#   - an assay result at a ratio is "A gains" or "B gains" when the
#     two-sided sign test over the seeds, ties left out, has p < alpha;
#   - a run reproduces when its Births in run.out, summed, exceed the
#     cells inoculated (Tierra counts those as births), or a census holds
#     more cells than were inoculated; a pair none of whose runs
#     reproduces is "not assayable";
#   - Holm's step-down procedure for a family of tests.
#
# Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
# all of it, under the terms of the Tierra license in tierra/license.h.
import math
import os
import re
import statistics

BIRTHS = re.compile(r'^\s*Births\s+(\d+)', re.M)


def tsv(path):
    with open(path) as f:
        head = f.readline().rstrip('\n').split('\t')
        return [dict(zip(head, ln.rstrip('\n').split('\t'))) for ln in f]


def sign_test(wins, losses):
    """Two-sided exact sign test, as tools/assay computes it."""
    n = wins + losses
    if n == 0:
        return 1.0
    k = min(wins, losses)
    return min(1.0, 2 * sum(math.comb(n, i) for i in range(k + 1)) / 2.0 ** n)


def holm(ps, alpha):
    """Indices rejected by Holm's step-down procedure."""
    order = sorted(range(len(ps)), key=lambda i: ps[i])
    out = set()
    for j, i in enumerate(order):
        if ps[i] >= alpha / (len(ps) - j):
            break
        out.add(i)
    return out


def reproduces(rundir, cells):
    text = open(os.path.join(rundir, 'run.out'), errors='replace').read()
    if sum(int(x) for x in BIRTHS.findall(text)) > cells:
        return True
    for r in tsv(os.path.join(rundir, 'census.tsv')):
        n = sum(int(v) for k, v in r.items()
                if k.startswith('lin_') or k == 'other')
        if n > cells:
            return True
    return False


def assay(d, ratios, alpha):
    """Per ratio: wins, ties, p, result, median share; and whether any run
    reproduced. None while the assay has not finished."""
    if not os.path.exists(os.path.join(d, 'report.txt')):
        return None
    rows = tsv(os.path.join(d, 'results.tsv'))
    out, any_rep = {}, False
    for ratio in ratios:
        a, b = (int(x) for x in ratio.split(':'))
        rs = [r for r in rows if r['ratio'] == ratio]
        wa = sum(1 for r in rs if r['outcome'] == 'A')
        wb = sum(1 for r in rs if r['outcome'] == 'B')
        shares = [float(r['final']) for r in rs if r['final'] != 'nan']
        rep = sum(1 for r in rs if reproduces(
            os.path.join(d, ratio.replace(':', '-'), r['seed']), a + b))
        any_rep = any_rep or rep > 0
        p = sign_test(wa, wb)
        out[ratio] = dict(
            wa=wa, wb=wb, ties=len(rs) - wa - wb, p=p, reproducing=rep,
            runs=len(rs),
            median=statistics.median(shares) if shares else float('nan'),
            result=('A' if wa > wb else 'B') if p < alpha else '=')
    return dict(ratios=out, assayable=any_rep)
