# expkit.py: shared parts of the experiment tools (X1 of
# docs/self-improvement-sketch.md): soup files, hashes and run manifests.
#
# One run = one binary = one manifest. A manifest records what is needed
# to repeat the run and to tie a number in a report to the run it came
# from: host, commit, binary, inputs, command, exit status, InstExe at the
# start and the end, and the hash of every output file.
#
# Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
# all of it, under the terms of the Tierra license in tierra/license.h.
import hashlib
import os
import re
import subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.realpath(__file__)))
TIERRA = os.path.join(ROOT, 'build/meson-release/tierra/tierra')

# every genetic operator of a soup file; 0 turns it off
OPERATORS = ('GenPerBkgMut', 'GenPerFlaw', 'GenPerMovMut', 'GenPerDivMut',
             'GenPerCroInsSamSiz', 'GenPerInsIns', 'GenPerDelIns',
             'GenPerCroIns', 'GenPerDelSeg', 'GenPerInsSeg', 'GenPerCroSeg')


def sha256(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for b in iter(lambda: f.read(1 << 20), b''):
            h.update(b)
    return h.hexdigest()


def commit():
    """HEAD of this repository, with '+dirty' if tracked files changed."""
    def git(*a):
        return subprocess.run(['git', '-C', ROOT] + list(a),
                              capture_output=True, text=True).stdout.strip()
    head = git('rev-parse', 'HEAD') or 'unknown'
    dirty = git('status', '--porcelain', '--untracked-files=no')
    return head + ('+dirty' if dirty else '')


def make_si(base, settings, inoculum, extra=None):
    """Text of a soup file: the variable lines of BASE with every
    KEY = VALUE of SETTINGS replaced (each key must occur once), then
    the lines KEY = VALUE of EXTRA (variables BASE does not have), then
    the inoculation list INOCULUM (genotype names and 'space N' lines);
    NumCells is set to its length."""
    lines = open(base).read().split('\n')
    out = []
    for ln in lines:
        if re.match(r'(\d|space|center)', ln):
            break
        out.append(ln)
    while out and not out[-1].strip():
        out.pop()
    settings = dict(settings, NumCells=len(inoculum))
    for key, val in settings.items():
        hits = [i for i, ln in enumerate(out)
                if re.match(r'%s = ' % re.escape(key), ln)]
        if len(hits) != 1:
            raise ValueError('%s: %s occurs %d times' % (base, key, len(hits)))
        i = hits[0]
        # a value of n words (WorldFactor) replaces the first n words
        n = max(1, len(str(val).split()))
        out[i] = re.sub(r'^(%s = )\S*%s' % (re.escape(key),
                                            r'(?:[ \t]+\S+)' * (n - 1)),
                        lambda m: m.group(1) + str(val), out[i])
    for key, val in (extra or {}).items():
        if any(re.match(r'%s = ' % re.escape(key), ln) for ln in out):
            raise ValueError('%s: %s is not extra' % (base, key))
        out.append('%s = %s' % (key, val))
    return '\n'.join(out) + '\n\n' + '\n'.join(inoculum) + '\n'


def write_manifest(rundir, fields, outputs):
    """Write RUNDIR/manifest: FIELDS (an ordered list of key, value), then
    the hash of every file of OUTPUTS (paths relative to RUNDIR) that
    exists."""
    with open(os.path.join(rundir, 'manifest'), 'w') as f:
        for k, v in fields:
            f.write('%s: %s\n' % (k, v))
        for p in outputs:
            full = os.path.join(rundir, p)
            if os.path.isfile(full):
                f.write('sha256 %s: %s\n' % (p, sha256(full)))
