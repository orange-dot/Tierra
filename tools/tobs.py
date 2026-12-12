# tobs.py: a small client of the simulator's observer interface
# (docs/observer.md, tierra/observer_proto.h), for the experiment tools.
#
# It covers what a tool needs to sample a run at fixed instruction
# counts: connect, step, wait for STEP_DONE, ask for genotypes and stats,
# quit; and the BIRTHS frames, which count every birth and genotype
# change with its parent; the world W and ecology E frames WORLD, EMAP
# and EVENTS (docs/ecology-sketch.md, section 14). The simulator must be started with --observe-paused=PATH, so that
# the first step starts at instruction 0 and every sample point depends
# only on the run, not on timing.
#
# Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
# all of it, under the terms of the Tierra license in tierra/license.h.
import os
import socket
import struct
import time

MAGIC = b'TOBS'
HDR = struct.Struct('<4sHHI')

REQ_SOUPMAP = 0x01
REQ_GENOTYPES = 0x03
REQ_STATS = 0x04
REQ_GENOME = 0x05
SUB_BIRTHS = 0x09
REQ_EXP = 0x0a
REQ_WORLD = 0x0b
REQ_EMAP = 0x0c
SUB_EVENTS = 0x0d
REQ_ARTIFACT = 0x0e
REQ_SOUP = 0x0f
REQ_AGORA = 0x16
CMD_STEP = 0x12
CMD_QUIT = 0x15

HELLO = 0x80
FRAME_BEGIN = 0x81
FRAME_CHUNK = 0x82
FRAME_END = 0x83
ACK = 0x90
ERROR = 0x91
VALUE = 0x92
STEP_DONE = 0x93

KIND_GENOTYPES = 3
KIND_STATS = 4
KIND_GENOME = 5
KIND_BIRTHS = 8
KIND_EXP = 9
KIND_WORLD = 10
KIND_EMAP = 11
KIND_EVENTS = 12
KIND_SOUP = 14

EVENT = struct.Struct('<II4sQI4sQIQ')
EVENT_KINDS = {1: 'divide', 2: 'mutate', 3: 'inject'}
NOORIGIN = 2 ** 64 - 1
ECO_EVENT = struct.Struct('<IQ5I')
ECO_KINDS = {1: 'joined', 2: 'colony-died', 3: 'laid', 4: 'reaped',
             5: 'transfer', 6: 'trial', 7: 'agora-use'}
TASKS = ('NOT', 'NAND', 'AND', 'ORN', 'OR', 'ANDN', 'NOR', 'XOR', 'EQU')
EXP_NAMES = ('work', 'movix', 'movixnz', 'rndd', 'inp', 'out') + \
    tuple('task_' + t for t in TASKS) + \
    ('split', 'join', 'divc', 'divcjoin', 'divcfull', 'coldeath', 'coldead',
     'lay', 'artreap', 'artuse', 'take', 'taken', 'takecell', 'takeart',
     'takedead', 'try', 'tryhit', 'trystep',
     'nnxown', 'nnxdau', 'nnxcell', 'nnxfree')


class Closed(Exception):
    """The simulator closed the socket: the run ended."""


class ObsError(Exception):
    pass


def fnv1a(code):
    """FNV-1a 32 of CODE (bytes), as the simulator hashes an artifact."""
    h = 2166136261
    for x in code:
        h = ((h ^ x) * 16777619) & 0xffffffff
    return h


def label(b):
    return b[:3].decode('ascii', 'replace')


class Client:
    def __init__(self, path, timeout=60.0):
        """Connect to PATH, waiting up to TIMEOUT seconds for the socket."""
        end = time.monotonic() + timeout
        while True:
            try:
                s = socket.socket(socket.AF_UNIX, socket.SOCK_SEQPACKET)
                s.connect(path)
                break
            except (FileNotFoundError, ConnectionRefusedError):
                s.close()
                if time.monotonic() > end:
                    raise
                time.sleep(0.02)
        self.s = s
        self.reqid = 0
        self.frames = {}
        self.births = []        # events of BIRTHS frames not yet taken
        self.events = []        # events of EVENTS frames not yet taken
        self.events_dropped = 0
        t, p = self._recv()
        if t != HELLO:
            raise ObsError('expected HELLO, got 0x%02x' % t)
        self.pid, self.soupsize, self.state, self.instexe, n = \
            struct.unpack_from('<IIIQI', p)
        off = 24
        self.mnemonics = []
        for _ in range(n):
            (ln,) = struct.unpack_from('<H', p, off)
            self.mnemonics.append(p[off + 2:off + 2 + ln].decode())
            off += 2 + ln
        # RAM (step A7): first slot and size; 0, 0 without (or from an
        # older simulator)
        self.rambase, self.ramsize = (struct.unpack_from('<II', p, off)
                                      if off + 8 <= len(p) else (0, 0))

    def close(self):
        self.s.close()

    def _recv(self):
        m = self.s.recv(65536)
        if not m:
            raise Closed()
        magic, ver, typ, ln = HDR.unpack_from(m)
        if magic != MAGIC or ver != 1:
            raise ObsError('bad header')
        return typ, m[HDR.size:HDR.size + ln]

    def _send(self, typ, pay=b''):
        self.reqid += 1
        body = struct.pack('<I', self.reqid) + pay
        self.s.send(HDR.pack(MAGIC, 1, typ, len(body)) + body)
        return self.reqid

    def _wait(self, reqid, want):
        """Read until the reply to REQID: a frame payload (WANT 'frame'),
        an ACK, STEP_DONE or VALUE. Frames sent unasked are ignored."""
        while True:
            t, p = self._recv()
            if t == FRAME_BEGIN:
                fid, rid, kind, ie, dropped, ln = \
                    struct.unpack_from('<IIIQII', p)
                if dropped:
                    raise ObsError('%d frames dropped' % dropped)
                self.frames[fid] = [rid, kind, ie, bytearray()]
            elif t == FRAME_CHUNK:
                fid, off = struct.unpack_from('<II', p)
                self.frames[fid][3] += p[8:]
            elif t == FRAME_END:
                (fid,) = struct.unpack_from('<I', p)
                rid, kind, ie, data = self.frames.pop(fid)
                if kind == KIND_BIRTHS:
                    self._births(ie, bytes(data))
                elif kind == KIND_EVENTS:
                    self._events(ie, bytes(data))
                elif rid == reqid and want == 'frame':
                    return kind, ie, bytes(data)
            elif t == ERROR:
                rid, code = struct.unpack_from('<II', p)
                (ln,) = struct.unpack_from('<H', p, 8)
                if rid == reqid:
                    raise ObsError('error %d: %s' %
                                   (code, p[10:10 + ln].decode()))
            elif t in (ACK, STEP_DONE, VALUE):
                (rid,) = struct.unpack_from('<I', p)
                if rid == reqid and want == t:
                    return p

    def _births(self, ie, d):
        lost, n = struct.unpack_from('<II', d)
        if lost:
            raise ObsError('%d birth events lost in the simulator' % lost)
        for i in range(n):
            k, ps, pl, po, cs, cl, co, cnt, first = EVENT.unpack_from(
                d, 8 + EVENT.size * i)
            self.births.append(dict(
                kind=EVENT_KINDS.get(k, str(k)), psize=ps, plabel=label(pl),
                porigin=None if po == NOORIGIN else po, csize=cs,
                clabel=label(cl), corigin=None if co == NOORIGIN else co,
                count=cnt, first=first, frame=ie))

    def _events(self, ie, d):
        dropped, n = struct.unpack_from('<II', d)
        self.events_dropped += dropped
        for i in range(n):
            k, work, *f = ECO_EVENT.unpack_from(d, 8 + ECO_EVENT.size * i)
            self.events.append(dict(kind=ECO_KINDS.get(k, str(k)),
                                    work=work, f=tuple(f), frame=ie))

    def subscribe_events(self):
        """Ask for EVENTS frames; their events collect in self.events."""
        self._wait(self._send(SUB_EVENTS), ACK)

    def take_events(self):
        """The ecology events received so far, oldest first."""
        out, self.events = self.events, []
        return out

    def world(self):
        """(InstExe, dict) of the WORLD frame: world W state, per-task
        counts of live cells and the ecology E summary; None if world W
        is off."""
        rid = self._send(REQ_WORLD)
        kind, ie, d = self._wait(rid, 'frame')
        on, eflags = struct.unpack_from('<II', d)
        if not on:
            return ie, None
        phase, period, offset, bits, rewarded, cells = \
            struct.unpack_from('<QQQIII', d, 8)
        tasks = struct.unpack_from('<9I', d, 44)
        col, mem, art, artmem = struct.unpack_from('<4I', d, 80)
        cpus = struct.unpack_from('<4I', d, 96)
        pools = (dict(zip(TASKS, struct.unpack_from('<9I', d, 112)))
                 if eflags & 8 else None)     # thousandths of a bonus
        return ie, dict(pools=pools, eco=bool(eflags & 1), colonies_on=bool(eflags & 2),
                        artifacts_on=bool(eflags & 4), phase=phase,
                        period=period, offset=offset, bits=bits,
                        rewarded=rewarded, cells=cells,
                        tasks=dict(zip(TASKS, tasks)), colonies=col,
                        members=mem, artifacts=art, artmem=artmem,
                        cpus=cpus)

    def emap(self):
        """(InstExe, cells, artifacts) of the EMAP frame; cells and
        artifacts are lists of dicts; (InstExe, None, None) if world W is
        off."""
        rid = self._send(REQ_EMAP)
        kind, ie, d = self._wait(rid, 'frame')
        (on,) = struct.unpack_from('<I', d)
        if not on:
            return ie, None, None
        (n,) = struct.unpack_from('<I', d, 4)
        off, cells = 8, []
        for _ in range(n):
            slot, addr, size, daddr, dsize, done, merit, serial, founder, \
                ncpu, _pad = struct.unpack_from('<5IHHIIHH', d, off)
            off += 36
            ips = struct.unpack_from('<%dI' % ncpu, d, off)
            off += 4 * ncpu
            cells.append(dict(slot=slot, addr=addr, size=size, daddr=daddr,
                              dsize=dsize, done=done, merit=merit,
                              colony=serial, founder=founder, ips=ips))
        (m,) = struct.unpack_from('<I', d, off)
        off += 4
        arts = []
        for _ in range(m):
            slot, addr, size, serial, uses, laid, last, lsize = \
                struct.unpack_from('<5IQQI', d, off)
            lab = label(d[off + 40:off + 44])
            off += 44
            arts.append(dict(slot=slot, addr=addr, size=size, serial=serial,
                             uses=uses, laid=laid, lastuse=last,
                             layer='%04d%s' % (lsize, lab)))
        # after the work units now (step E4), the agora's records (step
        # A4): as above with 'aid' and 'origin', appended to the artifacts
        off += 8
        if off + 4 <= len(d):
            (k,) = struct.unpack_from('<I', d, off)
            off += 4
            for _ in range(k):
                slot, addr, size, serial, uses = \
                    struct.unpack_from('<5I', d, off)
                aid, origin = struct.unpack_from('<II', d, off + 44)
                off += 52
                arts.append(dict(slot=slot, addr=addr, size=size,
                                 serial=serial, uses=uses, aid=aid,
                                 origin=origin))
        return ie, cells, arts

    def soupmap(self):
        """(InstExe, map) of the SOUPMAP frame: per soup slot 0 for memory
        of no cell in the slicer queue, else 1 plus a genotype index (bit
        31 for daughter memory)."""
        rid = self._send(REQ_SOUPMAP)
        kind, ie, d = self._wait(rid, 'frame')
        (n,) = struct.unpack_from('<I', d)
        off = 4 + 8 * n
        (size,) = struct.unpack_from('<I', d, off)
        return ie, struct.unpack_from('<%dI' % size, d, off + 4)

    def artifact(self, slot):
        """(InstExe, record, code) of the artifact in SLOT (REQ_ARTIFACT):
        the record as an artifact of emap() with 'hash', the FNV-1a 32 of
        its code when laid, 'royalties' (tasks credited to its layer),
        'shields' (uses that moved its layer down) and 'layerslot' (the
        living layer's slot, None if dead), and its code as bytes;
        ObsError if SLOT holds no artifact."""
        rid = self._send(REQ_ARTIFACT, struct.pack('<I', slot))
        kind, ie, d = self._wait(rid, 'frame')
        slot, addr, size, serial, uses, laid, last, lsize = \
            struct.unpack_from('<5IQQI', d)
        rec = dict(slot=slot, addr=addr, size=size, serial=serial,
                   uses=uses, laid=laid, lastuse=last,
                   layer='%04d%s' % (lsize, label(d[40:44])))
        rec['hash'], rec['royalties'], rec['shields'], ls, n = \
            struct.unpack_from('<5I', d, 44)
        rec['layerslot'] = ls - 1 if ls else None
        # the agora (step A4): its entry number (0: not the agora's) and
        # origin soup, after the code
        rec['aid'], rec['origin'] = (struct.unpack_from('<II', d, 64 + n)
                                     if len(d) >= 72 + n else (0, 0))
        return ie, rec, d[64:64 + n]

    def agora(self):
        """(InstExe, dict) of the AGORA frame (docs/observer.md): the
        parameters, 'soups', 'self', 'barrier', 'base', the counters,
        'shares' (per soup u, share, used) and 'entries' (dicts); None
        without an agora."""
        rid = self._send(REQ_AGORA)
        kind, ie, d = self._wait(rid, 'frame')
        (on,) = struct.unpack_from('<I', d)
        if not on:
            return ie, None
        v = struct.unpack_from('<16I', d, 4)
        a = dict(zip(('size', 'entries', 'promote', 'halflife', 'floor',
                      'sham', 'soups', 'self', 'barrier', 'base', 'promo',
                      'dup', 'big', 'full', 'evict', 'compact'), v))
        off = 68
        a['shares'] = []
        for _ in range(a['soups']):
            u, share, used = struct.unpack_from('<QII', d, off)
            a['shares'].append(dict(u=u, share=share, used=used))
            off += 16
        (n,) = struct.unpack_from('<I', d, off)
        off += 4
        a['entries'] = []
        for _ in range(n):
            aid, origin, place, size, h, epoch, u, uses, usesum, slot = \
                struct.unpack_from('<6IQIQI', d, off)
            a['entries'].append(dict(aid=aid, origin=origin, place=place,
                                     size=size, hash=h, epoch=epoch, u=u,
                                     uses=uses, usesum=usesum,
                                     slot=slot - 1 if slot else None))
            off += 48
        return ie, a

    def soup(self, addr=0, n=2 ** 32 - 1):
        """(InstExe, address, opcodes) of N instructions of the soup from
        ADDR (wrapping; at most the soup size)."""
        rid = self._send(REQ_SOUP, struct.pack('<II', addr, n))
        kind, ie, d = self._wait(rid, 'frame')
        a, k = struct.unpack_from('<II', d)
        return ie, a, d[8:8 + k]

    def subscribe_births(self):
        """Ask for BIRTHS frames; their events collect in self.births."""
        self._wait(self._send(SUB_BIRTHS), ACK)

    def take_births(self):
        """The events received so far, oldest first; empties the list.
        After step() returns, they cover every event up to its end: the
        simulator queues the frame before the reply to any later
        request."""
        out, self.births = self.births, []
        return out

    def step(self, n):
        """Run at least N more instructions; return InstExe at the pause."""
        rid = self._send(CMD_STEP, struct.pack('<Q', n))
        self._wait(rid, ACK)
        p = self._wait(rid, STEP_DONE)
        (ie,) = struct.unpack_from('<Q', p, 4)
        return ie

    def genotypes(self):
        """(InstExe, [dict]) of every genotype with a population."""
        rid = self._send(REQ_GENOTYPES)
        kind, ie, d = self._wait(rid, 'frame')
        (n,) = struct.unpack_from('<I', d)
        out = []
        for i in range(n):
            o = 4 + 36 * i
            size, = struct.unpack_from('<I', d, o)
            lab = label(d[o + 4:o + 8])
            pop, mem, om, oi, psize = struct.unpack_from('<IIIII', d, o + 8)
            plab = label(d[o + 28:o + 32])
            (maxpop,) = struct.unpack_from('<I', d, o + 32)
            out.append(dict(size=size, label=lab, pop=pop, mem=mem,
                            origin=om * 1000000 + oi, psize=psize,
                            plabel=plab, maxpop=maxpop))
        return ie, out

    def stats(self):
        """(InstExe, dict) of the simulator's report fields."""
        rid = self._send(REQ_STATS)
        kind, ie, d = self._wait(rid, 'frame')
        (instexe, gens) = struct.unpack_from('<Qd', d)
        u = struct.unpack_from('<9I', d, 16)
        f = struct.unpack_from('<3d', d, 52)
        births, deaths = struct.unpack_from('<II', d, 76)
        return ie, dict(instexe=instexe, generations=gens, cells=u[0],
                        genotypes=u[1], sizes=u[2], avgsize=u[8],
                        births=births, deaths=deaths)

    def exp(self):
        """(InstExe, dict) of the experiment state (REQ_EXP): active,
        work units and the use counters movix, movixnz, rndd, those of
        world W (inp, out, the first credits of each task) and those of
        ecology E (EXP_NAMES)."""
        rid = self._send(REQ_EXP)
        kind, ie, d = self._wait(rid, 'frame')
        active, n = struct.unpack_from('<II', d)
        v = struct.unpack_from('<%dQ' % n, d, 8)
        return ie, dict(dict(zip(EXP_NAMES, v)), active=active)

    def genome(self, size, lab):
        rid = self._send(REQ_GENOME, struct.pack('<I', size) +
                         lab.encode() + b'\0')
        kind, ie, d = self._wait(rid, 'frame')
        (n,) = struct.unpack_from('<I', d, 8)
        return d[12:12 + n]

    def quit(self):
        """Save and end the run, as at the end of any run."""
        rid = self._send(CMD_QUIT)
        try:
            self._wait(rid, ACK)
        except Closed:
            pass


def sockpath(directory):
    """A socket path inside DIRECTORY that fits sun_path (108 bytes)."""
    p = os.path.join(os.path.abspath(directory), 'obs.sock')
    if len(p.encode()) < 100:
        return p
    rt = os.environ.get('XDG_RUNTIME_DIR', '/tmp')
    os.makedirs(os.path.join(rt, 'tierra'), mode=0o700, exist_ok=True)
    return os.path.join(rt, 'tierra', 'tool-%d-%d.sock' %
                        (os.getpid(), time.monotonic_ns() % 1000000007))
