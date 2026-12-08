# tobs.py: a small client of the simulator's observer interface
# (docs/observer.md, tierra/observer_proto.h), for the experiment tools.
#
# It covers what a tool needs to sample a run at fixed instruction
# counts: connect, step, wait for STEP_DONE, ask for genotypes and stats,
# quit; and the BIRTHS frames, which count every birth and genotype
# change with its parent. The simulator must be started with --observe-paused=PATH, so that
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

REQ_GENOTYPES = 0x03
REQ_STATS = 0x04
REQ_GENOME = 0x05
SUB_BIRTHS = 0x09
REQ_EXP = 0x0a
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

EVENT = struct.Struct('<II4sQI4sQIQ')
EVENT_KINDS = {1: 'divide', 2: 'mutate', 3: 'inject'}
NOORIGIN = 2 ** 64 - 1


class Closed(Exception):
    """The simulator closed the socket: the run ended."""


class ObsError(Exception):
    pass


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
        work units and the use counters movix, movixnz, rndd, and those
        of world W (inp, out, the first credits of each task)."""
        rid = self._send(REQ_EXP)
        kind, ie, d = self._wait(rid, 'frame')
        active, n = struct.unpack_from('<II', d)
        v = struct.unpack_from('<%dQ' % n, d, 8)
        names = ('work', 'movix', 'movixnz', 'rndd', 'inp', 'out',
                 'task_NOT', 'task_NAND', 'task_AND', 'task_ORN', 'task_OR',
                 'task_ANDN', 'task_NOR', 'task_XOR', 'task_EQU')
        return ie, dict(dict(zip(names, v)), active=active)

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
