/* observer.c - the observer interface of the simulator (Phase 4)
 *
 * The simulator is the only authority over the run; clients observe it
 * and send a few commands (docs/observer.md, wire format in
 * observer_proto.h).
 *
 * - Enabled with --observe or --observe=PATH. The default path is
 *   $XDG_RUNTIME_DIR/tierra/<pid>.sock. --observe-paused[=PATH] starts
 *   paused, before the first slice, so that a client can sample the run
 *   at instruction counts that do not depend on timing.
 * - ObsTick runs between slices, in the simulator's only thread. It
 *   touches the socket only every OBS_POLL_INSTR instructions, or at every
 *   slice while a step is running, and blocks only while paused.
 * - Reading the state for a snapshot never calls anything with side
 *   effects: no genebank access on disk, no RNG, no allocator of the
 *   simulator. A slow or stalled client cannot change the run: its frames
 *   are dropped, whole and oldest first (event and size frames apart
 *   from the others), and only a full queue of command
 *   replies disconnects it.
 */

#include "license.h"
#include "tierra.h"
#include "globals.h"
#include "observer_proto.h"
#include "multisoup.h"           /* MS_MAXSOUPS */

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>

#define OBS_POLL_INSTR 100000    /* instructions between two polls */
#define OBS_MAXCLIENTS 8
#define OBS_CTRLMAX 64           /* queued replies; more disconnects */
#define OBS_FRAMEMAX 8           /* queued frames of a class (obs_frame) */

typedef struct
{   uint8_t *buf;
    uint32_t len;
} ObsPacket;

typedef struct
{   ObsPacket *pkt;              /* begin, chunks, end */
    uint32_t npkt;
    uint32_t next;               /* next packet to send; > 0: started */
    uint32_t kind;               /* OBS_FRAME_... */
} ObsFrame;

typedef struct
{   int fd;
    ObsPacket ctrl[OBS_CTRLMAX];
    uint32_t nctrl;
    ObsFrame frame[2 * OBS_FRAMEMAX];   /* both classes, in order */
    uint32_t nframe;
    uint32_t dropped;            /* frames dropped since the last begun */
    bool sizepop;                /* subscribed to SIZEPOP frames */
    bool births;                 /* subscribed to BIRTHS frames */
    bool events;                 /* subscribed to EVENTS frames */
    bool gone;                   /* sending failed: read what is left */
} ObsClient;

static bool obson;
static int lfd = -1;
static char sockpath[sizeof(((struct sockaddr_un *)0)->sun_path)];
static ObsClient client[OBS_MAXCLIENTS];
static uint64_t nextpoll;
static bool paused;
static bool quit;                /* CMD_QUIT: end the run (ObsQuit) */
static bool stepping;
static uint64_t steptarget;
static ObsClient *stepper;       /* asked for the running step, or null */
static uint32_t stepreq;         /* its request id, for STEP_DONE */
static uint32_t frameid;

/* sizes whose population changed since the last poll (Phase 8): the
 * audio server's event stream, as an observer frame */
static uint8_t *szdirty;
static int32_t *szlist;
static int32_t nsz, capsz;
static int nsubs;

/* births and genotype changes since the last poll, one record per kind,
 * parent and child genotype, with a count (BIRTHS frames); a genotype is
 * its size, label and origin, because Tierra gives the label of a
 * genotype that was not saved to a later one */
typedef struct
{   uint32_t kind;
    int32_t psize, csize;
    int8_t plabel[4], clabel[4];
    uint64_t porigin, corigin;
    uint32_t count;
    uint64_t first;              /* InstExe of the first in the poll */
} ObsEv;

static ObsEv *ev;
static uint32_t nev, capev;
static uint32_t *evhash;         /* open addressing, 1 + index; 2 * capev */
static uint32_t evlost;          /* events not counted: out of memory */
static int nbirths;              /* clients subscribed to BIRTHS */

/* ecology events (ObsEco), sent in EVENTS frames */
typedef struct
{   uint32_t kind;
    uint64_t work;
    uint32_t f[5];
} ObsEcoEv;
static ObsEcoEv ecoev[OBS_ECO_MAXEV];
static uint32_t necoev;
static uint32_t ecodropped;      /* events dropped since the last frame */
static int nevents;              /* clients subscribed to EVENTS */

static uint64_t instexe(void)
{   return (uint64_t)InstExe.m * 1000000u + (uint64_t)InstExe.i;
}

/* ---- a growing byte buffer for frame payloads ---- */

typedef struct
{   uint8_t *p;
    size_t n, cap;
    bool fail;
} Buf;

static uint8_t *bgrow(Buf *b, size_t n)
{   if (b->fail)
        return nullptr;
    if (b->n + n > b->cap)
    {   size_t cap = b->cap ? b->cap : 4096;
        uint8_t *p;

        while (cap < b->n + n)
            cap *= 2;
        if (!(p = realloc(b->p, cap)))
        {   b->fail = true;
            return nullptr;
        }
        b->p = p;
        b->cap = cap;
    }
    b->n += n;
    return b->p + b->n - n;
}

static void b32(Buf *b, uint32_t v)
{   uint8_t *p = bgrow(b, 4);
    if (p)
        obs_put32(p, v);
}

static void b64(Buf *b, uint64_t v)
{   uint8_t *p = bgrow(b, 8);
    if (p)
        obs_put64(p, v);
}

/* the same, for agora.c's AgoraFrame */
static void fb32(void *b, uint32_t v)
{   b32((Buf *)b, v);
}

static void fb64(void *b, uint64_t v)
{   b64((Buf *)b, v);
}

static void bdbl(Buf *b, double d)
{   uint64_t v;

    memcpy(&v, &d, sizeof v);
    b64(b, v);
}

static void blabel(Buf *b, const int8_t label[4])
{   uint8_t *p = bgrow(b, 4);

    if (p)
    {   memcpy(p, label, 3);
        p[3] = 0;
    }
}

static void bstr(Buf *b, const char *s)
{   size_t n = strlen(s);
    uint8_t *p = bgrow(b, 2 + n);

    if (p)
    {   obs_put16(p, (uint16_t)n);
        memcpy(p + 2, s, n);
    }
}

/* ---- packets and queues ---- */

static bool packet(ObsPacket *pk, uint16_t type, const uint8_t *pay,
    uint32_t len)
{   if (!(pk->buf = malloc(OBS_HDRSIZE + len)))
        return false;
    obs_header(pk->buf, type, len);
    if (len)
        memcpy(pk->buf + OBS_HDRSIZE, pay, len);
    pk->len = OBS_HDRSIZE + len;
    return true;
}

static void dropclient(ObsClient *c)
{   uint32_t i, j;

    if (c == stepper)
        stepper = nullptr;
    if (c->sizepop)
        nsubs--;
    if (c->births)
        nbirths--;
    if (c->events)
        nevents--;
    if (c->fd >= 0)
        close(c->fd);
    for (i = 0; i < c->nctrl; i++)
        free(c->ctrl[i].buf);
    for (i = 0; i < c->nframe; i++)
    {   for (j = 0; j < c->frame[i].npkt; j++)
            free(c->frame[i].pkt[j].buf);
        free(c->frame[i].pkt);
    }
    memset(c, 0, sizeof *c);
    c->fd = -1;
}

/* queue a command reply; a full queue disconnects the client */
static void ctrl(ObsClient *c, uint16_t type, const Buf *pay)
{   if (pay->fail || c->nctrl == OBS_CTRLMAX ||
        !packet(&c->ctrl[c->nctrl], type, pay->p, (uint32_t)pay->n))
    {   dropclient(c);
        return;
    }
    c->nctrl++;
}

static void ack(ObsClient *c, uint32_t reqid)
{   Buf b = { 0 };

    b32(&b, reqid);
    b32(&b, paused ? OBS_PAUSED : OBS_RUNNING);
    b64(&b, instexe());
    ctrl(c, OBS_ACK, &b);
    free(b.p);
}

static void obs_error(ObsClient *c, uint32_t reqid, uint32_t code,
    const char *msg)
{   Buf b = { 0 };

    b32(&b, reqid);
    b32(&b, code);
    bstr(&b, msg);
    ctrl(c, OBS_ERROR, &b);
    free(b.p);
}

static void freeframe(ObsFrame *f)
{   uint32_t j;

    for (j = 0; j < f->npkt; j++)
        free(f->pkt[j].buf);
    free(f->pkt);
}

/* a frame of the stream class (obs_frame) */
static bool isstream(uint32_t kind)
{   return kind == OBS_FRAME_EVENTS || kind == OBS_FRAME_SIZEPOP;
}

/* the frames of one class (stream: droppable) in a client's queue */
static uint32_t queued(const ObsClient *c, bool stream)
{   uint32_t i, n = 0;

    for (i = 0; i < c->nframe; i++)
        n += isstream(c->frame[i].kind) == stream;
    return n;
}

/* queue a frame: the payload split into chunks between begin and end */
static void obs_frame(ObsClient *c, uint32_t reqid, uint32_t kind,
    const Buf *pay)
{   ObsFrame f = { 0 };
    uint32_t nchunk, i, off, n;
    uint8_t hd[40];

    if (pay->fail)
    {   obs_error(c, reqid, OBS_ERR_BADMSG, "out of memory");
        return;
    }
    nchunk = (uint32_t)((pay->n + OBS_CHUNK - 1) / OBS_CHUNK);
    if (!(f.pkt = calloc(nchunk + 2, sizeof *f.pkt)))
        return;
    f.kind = kind;
    frameid++;
    obs_put32(hd, frameid);
    obs_put32(hd + 4, reqid);
    obs_put32(hd + 8, kind);
    obs_put64(hd + 12, instexe());
    obs_put32(hd + 20, 0);                   /* dropped: set when sent */
    obs_put32(hd + 24, (uint32_t)pay->n);
    if (!packet(&f.pkt[f.npkt++], OBS_FRAME_BEGIN, hd, 28))
        goto fail;
    for (i = 0, off = 0; i < nchunk; i++, off += n)
    {   uint8_t *p;

        n = (uint32_t)(pay->n - off < OBS_CHUNK ? pay->n - off : OBS_CHUNK);
        if (!(p = malloc(8 + n)))
            goto fail;
        obs_put32(p, frameid);
        obs_put32(p + 4, off);
        memcpy(p + 8, pay->p + off, n);
        if (!packet(&f.pkt[f.npkt], OBS_FRAME_CHUNK, p, 8 + n))
        {   free(p);
            goto fail;
        }
        free(p);
        f.npkt++;
    }
    obs_put32(hd, frameid);
    if (!packet(&f.pkt[f.npkt++], OBS_FRAME_END, hd, 4))
        goto fail;
    /* frames come in two classes, the EVENTS and SIZEPOP streams (one
     * frame at every poll) and the rest (replies to requests, BIRTHS),
     * with up to OBS_FRAMEMAX each, so that neither pushes out the
     * other; a full class drops its oldest frame that has not started */
    if (queued(c, isstream(kind)) == OBS_FRAMEMAX)
    {   for (i = 0; i < c->nframe && (c->frame[i].next ||
            isstream(c->frame[i].kind) != isstream(kind)); i++)
            ;
        freeframe(&c->frame[i]);
        memmove(&c->frame[i], &c->frame[i + 1],
            (c->nframe - i - 1) * sizeof c->frame[0]);
        c->nframe--;
        c->dropped++;
    }
    c->frame[c->nframe++] = f;
    return;
fail:
    freeframe(&f);
}

/* send what the socket takes now: replies first, then frames */
/* the client has closed its end: send nothing more, but keep reading,
 * so that a quit it sent before closing is still done (service drops it
 * at the end of what it sent) */
static void gone(ObsClient *c)
{   uint32_t i, j;

    c->gone = true;
    for (i = 0; i < c->nctrl; i++)
        free(c->ctrl[i].buf);
    for (i = 0; i < c->nframe; i++)
    {   for (j = 0; j < c->frame[i].npkt; j++)
            free(c->frame[i].pkt[j].buf);
        free(c->frame[i].pkt);
    }
    c->nctrl = c->nframe = 0;
}

static void flush(ObsClient *c)
{   if (c->gone)
    {   gone(c);
        return;
    }
    while (c->fd >= 0 && c->nctrl)
    {   if (send(c->fd, c->ctrl[0].buf, c->ctrl[0].len,
            MSG_DONTWAIT | MSG_NOSIGNAL) < 0)
        {   if (errno != EAGAIN && errno != EWOULDBLOCK)
                gone(c);
            return;
        }
        free(c->ctrl[0].buf);
        memmove(&c->ctrl[0], &c->ctrl[1], --c->nctrl * sizeof c->ctrl[0]);
    }
    while (c->fd >= 0 && c->nframe)
    {   ObsFrame *f = &c->frame[0];

        if (!f->next)                        /* starts now */
        {   obs_put32(f->pkt[0].buf + OBS_HDRSIZE + 20, c->dropped);
            c->dropped = 0;
        }
        while (f->next < f->npkt)
        {   if (send(c->fd, f->pkt[f->next].buf, f->pkt[f->next].len,
                MSG_DONTWAIT | MSG_NOSIGNAL) < 0)
            {   if (errno != EAGAIN && errno != EWOULDBLOCK)
                    gone(c);
                return;
            }
            f->next++;
        }
        freeframe(f);
        memmove(&c->frame[0], &c->frame[1], --c->nframe * sizeof c->frame[0]);
    }
}

/* ---- snapshots: read the state, call nothing with side effects ---- */

static void snap_cells(Buf *b)
{   Pcells cp = ce;
    int32_t k;

    b32(b, (uint32_t)NumCells);
    for (k = 0; k < NumCells && cp; k++)
    {   b32(b, (uint32_t)cp->mm.p);
        b32(b, (uint32_t)cp->mm.s);
        b32(b, (uint32_t)cp->md.p);
        b32(b, (uint32_t)cp->md.s);
        b32(b, (uint32_t)cp->d.gen.size);
        blabel(b, cp->d.gen.label);
        b32(b, (uint32_t)cp->c.n);
        b32(b, (uint32_t)cp->d.inst);
        b32(b, (uint32_t)cp->d.birthtime);
        b32(b, (uint32_t)cp->d.fecundity);
        cp = &cells[cp->q.n_time.a][cp->q.n_time.i];
    }
}

/*
 * snap_world - WORLD: world W and ecology E summary (docs/observer.md);
 *              per-task counts over the cells of the slicer queue
 */
static void snap_world(Buf *b)
{   uint32_t task[WORLD_NTASK] = { 0 }, cpus[4] = { 0 };
    uint32_t col = 0, mem = 0, art = 0, artmem = 0, n = 0;
    Pcells cp = ce;
    WCell *w;
    int32_t k;
    int t;

    b32(b, WorldOn);
    b32(b, (uint32_t)EcoOn | (uint32_t)EcoColonies << 1 |
        (uint32_t)EcoArtifacts << 2 |
        (uint32_t)(WorldOn && WorldInflow) << 3);
    if (!WorldOn)
        return;
    b64(b, (uint64_t)WorldPhase());
    b64(b, (uint64_t)WorldPeriod);
    b64(b, (uint64_t)WorldOffset);
    b32(b, (uint32_t)WorldBits);
    b32(b, WorldRewarded());
    for (k = 0; k < NumCells && cp; k++)
    {   n++;
        if ((w = WorldCell(cp->q.htis.a, cp->q.htis.i)) && w->used)
            for (t = 0; t < WORLD_NTASK; t++)
                if (w->done & (1u << t))
                    task[t]++;
        cpus[cp->c.n >= 4 ? 3 : (cp->c.n > 0 ? cp->c.n - 1 : 0)]++;
        cp = &cells[cp->q.n_time.a][cp->q.n_time.i];
    }
    b32(b, n);
    for (t = 0; t < WORLD_NTASK; t++)
        b32(b, task[t]);
    if (EcoOn)
        EcoSummary(&col, &mem, &art, &artmem);
    b32(b, col);
    b32(b, mem);
    b32(b, art);
    b32(b, artmem);
    for (t = 0; t < 4; t++)
        b32(b, cpus[t]);
    if (WorldInflow)    /* task pools (ED38): levels in thousandths */
        for (t = 0; t < WORLD_NTASK; t++)
            b32(b, (uint32_t)WorldPool(t));
}

/*
 * snap_emap - EMAP: per cell of the slicer queue its memory, tasks,
 *             colony and instruction pointers; then the artifacts in
 *             reaper-queue order (docs/observer.md)
 */
/* an artifact record of EMAP and ARTIFACT: 44 bytes */
static void bart(Buf *b, Pcells cp, ECell *e)
{   b32(b, cp->q.htis.a * (uint32_t)CelArSiz + cp->q.htis.i);
    b32(b, (uint32_t)cp->mm.p);
    b32(b, (uint32_t)cp->mm.s);
    b32(b, e->serial);
    b32(b, e->uses);
    b64(b, e->laid);
    b64(b, e->lastuse);
    b32(b, (uint32_t)e->lsize);
    blabel(b, e->llabel);
}

static void snap_emap(Buf *b)
{   Pcells cp = ce;
    WCell *w;
    ECell *f;
    uint32_t na = 0, k, c, slot;
    uint8_t *p;
    size_t at;

    b32(b, WorldOn);
    if (!WorldOn)
        return;
    b32(b, (uint32_t)NumCells);
    for (k = 0; k < (uint32_t)NumCells && cp; k++)
    {   slot = cp->q.htis.a * (uint32_t)CelArSiz + cp->q.htis.i;
        w = WorldCell(cp->q.htis.a, cp->q.htis.i);
        f = EcoOn && EcoColonies ? EcoColonyOf(cp) : nullptr;
        b32(b, slot);
        b32(b, (uint32_t)cp->mm.p);
        b32(b, (uint32_t)cp->mm.s);
        b32(b, (uint32_t)cp->md.p);
        b32(b, (uint32_t)cp->md.s);
        if ((p = bgrow(b, 4)))
        {   obs_put16(p, w && w->used ? w->done : 0);
            obs_put16(p + 2, EcoOn ? EcoTasks(cp) :
                (uint16_t)(w && w->used ? w->done : 0));
        }
        b32(b, f ? f->serial : 0);
        b32(b, f ? EcoOf(cp)->colony - 1 : slot);
        if ((p = bgrow(b, 4)))
        {   obs_put16(p, (uint16_t)cp->c.n);
            obs_put16(p + 2, 0);
        }
        for (c = 0; c < (uint32_t)cp->c.n; c++)
            b32(b, (uint32_t)cp->c.ar[c].ip);
        cp = &cells[cp->q.n_time.a][cp->q.n_time.i];
    }
    at = b->n;
    b32(b, 0);
    if (EcoArtifacts && TopReap)
        for (cp = TopReap; cp && cp != BottomDummy && cp != TopDummy;
            cp = &cells[cp->q.n_reap.a][cp->q.n_reap.i])
        {   ECell *e = EcoOf(cp);

            if (!e || e->kind != ECO_ARTIFACT)
                continue;
            na++;
            bart(b, cp, e);
            if (na > (uint32_t)(NumCelAr * CelArSiz))
                break;
        }
    if (!b->fail)
        obs_put32(b->p + at, na);
    b64(b, ExpWork);    /* the work units now, for the artifacts' ages */
    /* the agora's records (step A4), outside the reaper queue: u32 k,
     * then per record as above and u32 aid, u32 origin soup */
    if (AgoraOn)
    {   int32_t i, n = AgoraEntries();

        at = b->n;
        b32(b, 0);
        for (na = 0, i = 0; i < n; i++)
        {   Pcells r = AgoraRecord(i);
            ECell *e = r ? EcoOf(r) : nullptr;

            if (!e)
                continue;
            bart(b, r, e);
            b32(b, e->aid);
            b32(b, e->origin);
            na++;
        }
        if (!b->fail)
            obs_put32(b->p + at, na);
    }
}

typedef struct
{   int32_t size;
    int8_t label[4];
} GKey;

/* index of (size, label) in the dictionary, added if new */
static uint32_t gkey(GKey **dict, uint32_t *n, uint32_t *cap, int32_t size,
    const int8_t label[4])
{   uint32_t i;

    for (i = 0; i < *n; i++)
        if ((*dict)[i].size == size && !memcmp((*dict)[i].label, label, 3))
            return i;
    if (*n == *cap)
    {   GKey *d = realloc(*dict, (*cap ? *cap * 2 : 64) * sizeof **dict);

        if (!d)
            return UINT32_MAX;
        *dict = d;
        *cap = *cap ? *cap * 2 : 64;
    }
    (*dict)[*n].size = size;
    memcpy((*dict)[*n].label, label, 3);
    (*dict)[*n].label[3] = 0;
    return (*n)++;
}

static void snap_soupmap(Buf *b)
{   uint32_t *map, ngk = 0, cap = 0, gi, i;
    GKey *dict = nullptr;
    Pcells cp = ce;
    int32_t k, a;
    uint8_t *p;

    if (!(map = calloc((size_t)SoupSize, sizeof *map)))
    {   b->fail = true;
        return;
    }
    for (k = 0; k < NumCells && cp; k++)
    {   gi = gkey(&dict, &ngk, &cap, cp->d.gen.size, cp->d.gen.label);
        if (gi == UINT32_MAX)
            b->fail = true;
        else
        {   for (a = 0; a < cp->mm.s; a++)
                map[ad(cp->mm.p + a)] = gi + 1;
            for (a = 0; a < cp->md.s; a++)
                map[ad(cp->md.p + a)] = (gi + 1) | OBS_MAP_DAUGHTER;
        }
        cp = &cells[cp->q.n_time.a][cp->q.n_time.i];
    }
    b32(b, ngk);
    for (i = 0; i < ngk; i++)
    {   b32(b, (uint32_t)dict[i].size);
        blabel(b, dict[i].label);
    }
    b32(b, (uint32_t)SoupSize);
    if ((p = bgrow(b, (size_t)SoupSize * 4)))
        for (k = 0; k < SoupSize; k++)
            obs_put32(p + 4 * k, map[k]);
    free(dict);
    free(map);
}

static void snap_genotypes(Buf *b)
{   uint32_t n = 0;
    uint8_t *cnt = bgrow(b, 4);
    size_t at = cnt ? (size_t)(cnt - b->p) : 0;
    int32_t si, gi;

    for (si = 0; si < siz_sl && sl; si++)
    {   if (TNULL(sl[si]))
            continue;
        for (gi = 0; gi < sl[si]->a_num; gi++)
        {   GList *g = sl[si]->g[gi];

            if (TNULL(g) || g->pop <= 0)
                continue;
            b32(b, (uint32_t)g->gen.size);
            blabel(b, g->gen.label);
            b32(b, (uint32_t)g->pop);
            b32(b, (uint32_t)(g->pop * g->gen.size));
            b32(b, (uint32_t)g->originI.m);
            b32(b, (uint32_t)g->originI.i);
            b32(b, (uint32_t)g->parent.size);
            blabel(b, g->parent.label);
            b32(b, (uint32_t)g->MaxPop);
            n++;
        }
    }
    if (!b->fail)
        obs_put32(b->p + at, n);
}

static void snap_stats(Buf *b)
{   b64(b, instexe());
    bdbl(b, Generations);
    b32(b, (uint32_t)NumCells);
    b32(b, (uint32_t)NumGenotypes);
    b32(b, (uint32_t)NumSizes);
    b32(b, (uint32_t)Speed);
    b32(b, (uint32_t)RateMut);
    b32(b, (uint32_t)RateMovMut);
    b32(b, (uint32_t)RateFlaw);
    b32(b, (uint32_t)AgeAvg);
    b32(b, (uint32_t)AverageSize);
    bdbl(b, AvgPop);
    bdbl(b, FecundityAvg);
    bdbl(b, RepInstEff);
    b32(b, (uint32_t)FEBirthNum);
    b32(b, (uint32_t)FEDeathNum);
    b32(b, (uint32_t)MaxPop);
    b32(b, (uint32_t)MaxGenPop.size);
    blabel(b, MaxGenPop.label);
    b32(b, (uint32_t)MaxMemry);
    b32(b, (uint32_t)MaxGenMem.size);
    blabel(b, MaxGenMem.label);
    b32(b, (uint32_t)NumGenDG);
    b32(b, (uint32_t)GeneBnker);
}

/* the genome of a genotype: from the genebank in memory, else from a
 * living cell of that genotype; never from disk */
static bool snap_genome(Buf *b, int32_t size, const int8_t label[4])
{   const Instruction *g = nullptr;
    Pcells cp = ce;
    int32_t gi, k;
    uint8_t *p;

    if (size > 0 && size < siz_sl && sl && !TNULL(sl[size]))
        for (gi = 0; gi < sl[size]->a_num && !g; gi++)
        {   GList *gl = sl[size]->g[gi];

            if (!TNULL(gl) && !memcmp(gl->gen.label, label, 3) &&
                !TNULL(gl->genome))
                g = gl->genome;
        }
    for (k = 0; k < NumCells && cp && !g; k++)
    {   if (cp->d.gen.size == size && !memcmp(cp->d.gen.label, label, 3) &&
            cp->d.mg.s == size && cp->mm.p + cp->d.mg.p + size <= SoupSize)
            g = soup + cp->mm.p + cp->d.mg.p;
        cp = &cells[cp->q.n_time.a][cp->q.n_time.i];
    }
    if (!g)
        return false;
    b32(b, (uint32_t)size);
    blabel(b, label);
    b32(b, (uint32_t)size);
    if ((p = bgrow(b, (size_t)size)))
        memcpy(p, g, (size_t)size);
    return true;
}

/* ---- requests ---- */

static void logcmd(const char *what)
{   if (TierraLog && tfp_log)
    {   tfprintf(tfp_log, "\nobserver: %s at %d,%d\n", what, InstExe.m,
            InstExe.i);
        tfflush(tfp_log);
    }
}

static void request(ObsClient *c, const uint8_t *m, size_t n)
{   uint16_t type = obs_check(m, n);
    const uint8_t *pay = m + OBS_HDRSIZE;
    size_t len = n - OBS_HDRSIZE;
    uint32_t reqid;
    Buf b = { 0 };

    if (!type || len < 4)
    {   obs_error(c, 0, OBS_ERR_BADMSG, "malformed message");
        return;
    }
    reqid = obs_get32(pay);
    switch (type)
    {   case OBS_REQ_SOUPMAP:
            snap_soupmap(&b);
            obs_frame(c, reqid, OBS_FRAME_SOUPMAP, &b);
            break;
        case OBS_REQ_CELLS:
            snap_cells(&b);
            obs_frame(c, reqid, OBS_FRAME_CELLS, &b);
            break;
        case OBS_REQ_GENOTYPES:
            if (!GeneBnker)
                obs_error(c, reqid, OBS_ERR_NOGENEBANK, "GeneBnker is 0");
            else
            {   snap_genotypes(&b);
                obs_frame(c, reqid, OBS_FRAME_GENOTYPES, &b);
            }
            break;
        case OBS_REQ_STATS:
            snap_stats(&b);
            obs_frame(c, reqid, OBS_FRAME_STATS, &b);
            break;
        case OBS_REQ_EXP:
        {   /* u32 active, u32 n, then n u64: work units, then the use
             * counters (experiment.c); zeros without an experiment */
            int k;

            b32(&b, ExpOn);
            b32(&b, 1 + EXP_NCOUNT);
            b64(&b, ExpWork);
            for (k = 0; k < EXP_NCOUNT; k++)
                b64(&b, ExpCount[k]);
            obs_frame(c, reqid, OBS_FRAME_EXP, &b);
            break;
        }
        case OBS_REQ_WORLD:
            snap_world(&b);
            obs_frame(c, reqid, OBS_FRAME_WORLD, &b);
            break;
        case OBS_REQ_EMAP:
            snap_emap(&b);
            obs_frame(c, reqid, OBS_FRAME_EMAP, &b);
            break;
        case OBS_REQ_ARTIFACT:
        {   /* u32 slot: the record as in EMAP, u32 hash of the code when
             * laid, u32 royalties, u32 shields, u32 the living layer's
             * slot plus 1 (0: dead), u32 n, the n opcodes */
            uint32_t slot, k;
            Pcells cp;
            ECell *e;
            uint8_t *p;

            if (len < 8)
            {   obs_error(c, reqid, OBS_ERR_BADMSG, "short artifact request");
                break;
            }
            slot = obs_get32(pay + 4);
            cp = slot < (uint32_t)(NumCelAr * CelArSiz) ?
                &cells[slot / (uint32_t)CelArSiz][slot % (uint32_t)CelArSiz] :
                nullptr;
            if (!EcoArtifacts || !cp || !cp->ld || !(e = EcoOf(cp)) ||
                e->kind != ECO_ARTIFACT)
            {   obs_error(c, reqid, OBS_ERR_NOGENOME, "no artifact in slot");
                break;
            }
            bart(&b, cp, e);
            b32(&b, e->hash);
            b32(&b, e->royalties);
            b32(&b, e->shields);
            b32(&b, EcoLayerSlot(e));
            b32(&b, (uint32_t)cp->mm.s);
            if ((p = bgrow(&b, (size_t)cp->mm.s)))
                for (k = 0; k < (uint32_t)cp->mm.s; k++)
                    p[k] = (uint8_t)soup[ad(cp->mm.p + (int32_t)k)];
            b32(&b, e->agora ? e->aid : 0);     /* the agora (agora.c) */
            b32(&b, e->origin);
            obs_frame(c, reqid, OBS_FRAME_ARTIFACT, &b);
            break;
        }
        case OBS_REQ_SOUP:
        {   uint32_t at, n, k;
            uint8_t *p;

            if (len < 12)
            {   obs_error(c, reqid, OBS_ERR_BADMSG, "short soup request");
                break;
            }
            at = obs_get32(pay + 4) % (uint32_t)SoupSize;
            n = obs_get32(pay + 8);
            if (n > (uint32_t)SoupSize)
                n = (uint32_t)SoupSize;
            b32(&b, at);
            b32(&b, n);
            if ((p = bgrow(&b, n)))
                for (k = 0; k < n; k++)
                    p[k] = (uint8_t)soup[ad((int32_t)(at + k))];
            obs_frame(c, reqid, OBS_FRAME_SOUP, &b);
            break;
        }
        case OBS_SUB_EVENTS:
            if (!c->events)
            {   c->events = true;
                nevents++;
            }
            ack(c, reqid);
            break;
        case OBS_REQ_AGORA:     /* agora.c, AgoraFrame */
            AgoraFrame(&b, fb32, fb64);
            obs_frame(c, reqid, OBS_FRAME_AGORA, &b);
            break;
        case OBS_REQ_MIGRATION:
        {   /* u32 soups, u32 this soup, u32 epoch, then per soup u64
             * migrants mailed to it and u64 inserted from it; 0 soups
             * outside a multi-soup run */
            uint64_t to[MS_MAXSOUPS], from[MS_MAXSOUPS];
            uint32_t self = 0, ep = 0, n, k;

            n = MsMigration(to, from, &self, &ep);
            b32(&b, n);
            b32(&b, self);
            b32(&b, ep);
            for (k = 0; k < n && k < MS_MAXSOUPS; k++)
            {   b64(&b, to[k]);
                b64(&b, from[k]);
            }
            obs_frame(c, reqid, OBS_FRAME_MIGRATION, &b);
            break;
        }
        case OBS_REQ_GENOME:
        {   int8_t label[4] = { 0 };

            if (len < 12)
            {   obs_error(c, reqid, OBS_ERR_BADMSG, "short genome request");
                break;
            }
            memcpy(label, pay + 8, 3);
            if (snap_genome(&b, (int32_t)obs_get32(pay + 4), label))
                obs_frame(c, reqid, OBS_FRAME_GENOME, &b);
            else
                obs_error(c, reqid, OBS_ERR_NOGENOME, "genome not in memory");
            break;
        }
        case OBS_SUB_SIZEPOP:
            if (!c->sizepop)
            {   c->sizepop = true;
                nsubs++;
            }
            ack(c, reqid);
            break;
        case OBS_SUB_BIRTHS:
            if (!GeneBnker)
                obs_error(c, reqid, OBS_ERR_NOGENEBANK, "GeneBnker is 0");
            else
            {   if (!c->births)
                {   c->births = true;
                    nbirths++;
                }
                ack(c, reqid);
            }
            break;
        case OBS_CMD_PAUSE:
            paused = true;
            stepping = false;
            stepper = nullptr;
            logcmd("pause");
            ack(c, reqid);
            break;
        case OBS_CMD_RESUME:
            paused = false;
            stepping = false;
            stepper = nullptr;
            logcmd("resume");
            ack(c, reqid);
            break;
        case OBS_CMD_STEP:
            if (len < 12)
            {   obs_error(c, reqid, OBS_ERR_BADMSG, "short step command");
                break;
            }
            steptarget = instexe() + obs_get64(pay + 4);
            stepping = true;
            paused = false;
            stepper = c;
            stepreq = reqid;
            logcmd("step");
            ack(c, reqid);
            break;
        case OBS_CMD_SAVE:
            logcmd("save");
            WriteSoup(0);
            ack(c, reqid);
            break;
        case OBS_REQ_VAR:
        case OBS_CMD_SET:
        {   int8_t line[128];
            uint16_t sl;

            if (len < 6 || (sl = obs_get16(pay + 4)) > len - 6 ||
                sl >= sizeof line)
            {   obs_error(c, reqid, OBS_ERR_BADMSG, "bad string");
                break;
            }
            memcpy(line, pay + 6, sl);
            line[sl] = 0;
            if (type == OBS_REQ_VAR)
            {   if (!GetAVar(line, 0, 1, sizeof line))
                    obs_error(c, reqid, OBS_ERR_NOVAR,
                        "not a soup_in variable");
                else
                {   b32(&b, reqid);
                    bstr(&b, (const char *)vqu.name);
                    bstr(&b, (const char *)vqu.value);
                    ctrl(c, OBS_VALUE, &b);
                }
            }
            else if (!AlterVar(line, sizeof line))
                obs_error(c, reqid, OBS_ERR_NOVAR,
                    "not a soup_in variable that can change while running");
            else
            {   char what[160];

                snprintf(what, sizeof what, "set %s", (const char *)line);
                logcmd(what);
                ack(c, reqid);
            }
            break;
        }
        case OBS_CMD_QUIT:
            logcmd("quit");
            quit = true;
            paused = false;
            stepping = false;
            stepper = nullptr;
            ack(c, reqid);
            flush(c);
            break;
        default:
            obs_error(c, reqid, OBS_ERR_BADMSG, "unknown message type");
    }
    free(b.p);
}

static void hello(ObsClient *c)
{   Buf b = { 0 };
    int32_t i;

    b32(&b, (uint32_t)getpid());
    b32(&b, (uint32_t)SoupSize);
    b32(&b, paused ? OBS_PAUSED : OBS_RUNNING);
    b64(&b, instexe());
    b32(&b, (uint32_t)InstNum);
    for (i = 0; i < InstNum; i++)
        bstr(&b, (const char *)&(id[i].mn[0]));
    /* RAM (step A7): its first slot and size; 0 and 0 without */
    b32(&b, (uint32_t)(EcoRamReserved() ?
        SoupSize - AgoraReserved() - EcoRamReserved() : 0));
    b32(&b, (uint32_t)EcoRamReserved());
    ctrl(c, OBS_HELLO, &b);
    free(b.p);
}

/* accept new clients, read their requests, send what can be sent */
static void service(void)
{   uint8_t m[OBS_MAXMSG];
    ssize_t n;
    int fd, i;

    while ((fd = accept(lfd, nullptr, nullptr)) >= 0)
    {   fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);
        fcntl(fd, F_SETFD, FD_CLOEXEC);
        for (i = 0; i < OBS_MAXCLIENTS && client[i].fd >= 0; i++)
            ;
        if (i == OBS_MAXCLIENTS)
        {   close(fd);
            continue;
        }
        client[i].fd = fd;
        hello(&client[i]);
    }
    for (i = 0; i < OBS_MAXCLIENTS; i++)
    {   ObsClient *c = &client[i];

        while (c->fd >= 0 &&
            (n = recv(c->fd, m, sizeof m, MSG_DONTWAIT)) != 0)
        {   if (n < 0)
            {   if (errno != EAGAIN && errno != EWOULDBLOCK)
                    dropclient(c);
                break;
            }
            request(c, m, (size_t)n);
            /* send the reply now: the reply queue fills only when the
             * client does not read, not when it asks many at once */
            if (c->fd >= 0)
                flush(c);
        }
        if (c->fd >= 0 && (n == 0 || c->gone))
            dropclient(c);
        if (c->fd >= 0)
            flush(c);
    }
}

static void wait_events(int ms)
{   struct pollfd pf[OBS_MAXCLIENTS + 1];
    int i, n = 0;

    pf[n].fd = lfd;
    pf[n++].events = POLLIN;
    for (i = 0; i < OBS_MAXCLIENTS; i++)
        if (client[i].fd >= 0)
        {   pf[n].fd = client[i].fd;
            pf[n++].events = POLLIN |
                ((!client[i].gone && (client[i].nctrl || client[i].nframe)) ?
                POLLOUT : 0);
        }
    poll(pf, (nfds_t)n, ms);
}

/*
 * ObsQuit - a client asked to end the run: life() stops, and main saves
 *           and exits as at the end of any run
 */
bool ObsQuit(void)
{   return quit;
}

/*
 * ObsSizePop - the population of size class size changed (rambank.c, at
 *              birth and death, where the audio server sends its event)
 */
void ObsSizePop(int32_t size)
{   if (lfd < 0 || !nsubs || size < 0)
        return;
    if (size >= capsz)
    {   int32_t cap = capsz ? capsz : 256;
        uint8_t *d;
        int32_t *l;

        while (cap <= size)
            cap *= 2;
        if (!(d = realloc(szdirty, (size_t)cap)) ||
            !(l = realloc(szlist, (size_t)cap * sizeof *szlist)))
        {   if (d)
                szdirty = d;
            return;
        }
        memset(d + capsz, 0, (size_t)(cap - capsz));
        szdirty = d;
        szlist = l;
        capsz = cap;
    }
    if (!szdirty[size])
    {   szdirty[size] = 1;
        szlist[nsz++] = size;
    }
}

/* one SIZEPOP frame to every subscriber: u32 n, then n (size, population)
 * pairs, for the sizes that changed since the last poll */
static void send_sizepop(void)
{   Buf b = { 0 };
    int32_t k;
    int i;

    if (!nsz)
        return;
    b32(&b, (uint32_t)nsz);
    for (k = 0; k < nsz; k++)
    {   int32_t s = szlist[k];

        b32(&b, (uint32_t)s);
        b32(&b, (sl && s < siz_sl && !TNULL(sl[s])) ? (uint32_t)sl[s]->num_c
            : 0);
        szdirty[s] = 0;
    }
    nsz = 0;
    for (i = 0; i < OBS_MAXCLIENTS; i++)
        if (client[i].fd >= 0 && client[i].sizepop)
            obs_frame(&client[i], 0, OBS_FRAME_SIZEPOP, &b);
    free(b.p);
}

/*
 * ObsOrigin - the origin, in instructions, of genotype gi of size class
 *             size if it is in memory; OBS_NOORIGIN otherwise, and when no
 *             client takes BIRTHS frames. Reads only.
 */
uint64_t ObsOrigin(int32_t size, int32_t gi)
{   GList *g;

    if (lfd < 0 || !nbirths || !sl || size < 0 || size >= siz_sl ||
        TNULL(sl[size]) || gi < 0 || gi >= sl[size]->a_num)
        return OBS_NOORIGIN;
    g = sl[size]->g[gi];
    if (TNULL(g))
        return OBS_NOORIGIN;
    return (uint64_t)g->originI.m * 1000000u + (uint64_t)g->originI.i;
}

static uint32_t evkey(const ObsEv *e)
{   uint64_t h = 1469598103934665603u;
    const uint64_t f[] = { e->kind, (uint32_t)e->psize, (uint32_t)e->csize,
        (uint8_t)e->plabel[0] | (uint8_t)e->plabel[1] << 8 |
        (uint8_t)e->plabel[2] << 16, (uint8_t)e->clabel[0] |
        (uint8_t)e->clabel[1] << 8 | (uint8_t)e->clabel[2] << 16,
        e->porigin, e->corigin };

    for (size_t k = 0; k < sizeof f / sizeof f[0]; k++)
        h = (h ^ f[k]) * 1099511628211u;
    return (uint32_t)(h ^ (h >> 32));
}

static bool evsame(const ObsEv *a, const ObsEv *b)
{   return a->kind == b->kind && a->psize == b->psize &&
        a->csize == b->csize && !memcmp(a->plabel, b->plabel, 3) &&
        !memcmp(a->clabel, b->clabel, 3) && a->porigin == b->porigin &&
        a->corigin == b->corigin;
}

/* room for one more record: grow the records and rebuild the hash */
static bool evroom(void)
{   uint32_t cap, k, h;
    ObsEv *e;
    uint32_t *t;

    if (nev < capev)
        return true;
    cap = capev ? capev * 2 : 1024;
    if (!(e = realloc(ev, cap * sizeof *ev)))
        return false;
    ev = e;
    if (!(t = calloc((size_t)cap * 2, sizeof *t)))
        return false;
    free(evhash);
    evhash = t;
    capev = cap;
    for (k = 0; k < nev; k++)
    {   for (h = evkey(&ev[k]) & (cap * 2 - 1); evhash[h];
            h = (h + 1) & (cap * 2 - 1))
            ;
        evhash[h] = k + 1;
    }
    return true;
}

/*
 * ObsEvent - a cell of genotype (csize, clabel, corigin) came from one of
 *            genotype (psize, plabel, porigin): kind OBS_EV_DIVIDE,
 *            OBS_EV_MUTATE or OBS_EV_INJECT (bookeep.c, diskbank.c).
 *            Counted until the next poll, then sent in a BIRTHS frame.
 *            Does nothing unless a client takes BIRTHS frames.
 */
void ObsEvent(uint32_t kind, int32_t psize, const int8_t *plabel,
    uint64_t porigin, int32_t csize, const int8_t *clabel, uint64_t corigin)
{   ObsEv e = { .kind = kind, .psize = psize, .csize = csize,
        .porigin = porigin, .corigin = corigin };
    uint32_t h, mask;

    if (lfd < 0 || !nbirths)
        return;
    memcpy(e.plabel, plabel, 3);
    memcpy(e.clabel, clabel, 3);
    if (capev)
    {   mask = capev * 2 - 1;
        for (h = evkey(&e) & mask; evhash[h]; h = (h + 1) & mask)
            if (evsame(&ev[evhash[h] - 1], &e))
            {   ev[evhash[h] - 1].count++;
                return;
            }
    }
    if (!evroom())
    {   evlost++;
        return;
    }
    mask = capev * 2 - 1;
    for (h = evkey(&e) & mask; evhash[h]; h = (h + 1) & mask)
        ;
    e.count = 1;
    e.first = instexe();
    ev[nev] = e;
    evhash[h] = ++nev;
}

/* one BIRTHS frame to every subscriber: u32 events lost for want of
 * memory, u32 n, then n records (docs/observer.md). A subscriber's frames
 * are never dropped: while its queue is full the simulator waits. */
static void send_births(void)
{   Buf b = { 0 };
    uint32_t k;
    int i;

    if (!nbirths || (!nev && !evlost))
        return;
    b32(&b, evlost);
    b32(&b, nev);
    for (k = 0; k < nev; k++)
    {   b32(&b, ev[k].kind);
        b32(&b, (uint32_t)ev[k].psize);
        blabel(&b, ev[k].plabel);
        b64(&b, ev[k].porigin);
        b32(&b, (uint32_t)ev[k].csize);
        blabel(&b, ev[k].clabel);
        b64(&b, ev[k].corigin);
        b32(&b, ev[k].count);
        b64(&b, ev[k].first);
    }
    nev = 0;
    evlost = 0;
    if (capev)
        memset(evhash, 0, (size_t)capev * 2 * sizeof *evhash);
    for (i = 0; i < OBS_MAXCLIENTS; i++)
    {   ObsClient *c = &client[i];

        while (c->fd >= 0 && c->births && !c->gone &&
            queued(c, false) == OBS_FRAMEMAX)
        {   wait_events(200);
            service();
        }
        if (c->fd >= 0 && c->births && !c->gone)
            obs_frame(c, 0, OBS_FRAME_BIRTHS, &b);
    }
    free(b.p);
}

/*
 * ObsEcoWanted - a client takes EVENTS frames (ecology.c gathers events
 *                only then)
 */
bool ObsEcoWanted(void)
{   return lfd >= 0 && nevents > 0;
}

/*
 * ObsEco - an ecology event (ecology.c): kept until the next poll, at
 *          most OBS_ECO_MAXEV, the rest counted as dropped
 */
void ObsEco(uint32_t kind, uint32_t f0, uint32_t f1, uint32_t f2,
    uint32_t f3, uint32_t f4)
{   ObsEcoEv *e;

    if (lfd < 0 || !nevents)
        return;
    if (necoev == OBS_ECO_MAXEV)
    {   ecodropped++;
        return;
    }
    e = &ecoev[necoev++];
    e->kind = kind;
    e->work = ExpWork;
    e->f[0] = f0; e->f[1] = f1; e->f[2] = f2; e->f[3] = f3; e->f[4] = f4;
}

/* one EVENTS frame to every subscriber: u32 dropped, u32 n, then n
 * records of 32 bytes (docs/observer.md); none when nothing happened */
static void send_events(void)
{   Buf b = { 0 };
    uint32_t k, j;
    int i;

    if (!nevents || (!necoev && !ecodropped))
        return;
    b32(&b, ecodropped);
    b32(&b, necoev);
    for (k = 0; k < necoev; k++)
    {   b32(&b, ecoev[k].kind);
        b64(&b, ecoev[k].work);
        for (j = 0; j < 5; j++)
            b32(&b, ecoev[k].f[j]);
    }
    necoev = ecodropped = 0;
    for (i = 0; i < OBS_MAXCLIENTS; i++)
        if (client[i].fd >= 0 && client[i].events && !client[i].gone)
            obs_frame(&client[i], 0, OBS_FRAME_EVENTS, &b);
    free(b.p);
}

/* ---- the interface to the simulator ---- */

static void obs_cleanup(void)
{   int i;

    free(szdirty);
    free(szlist);
    free(ev);
    free(evhash);
    ev = nullptr;
    evhash = nullptr;
    nev = capev = 0;
    szdirty = nullptr;
    szlist = nullptr;
    nsz = capsz = 0;
    for (i = 0; i < OBS_MAXCLIENTS; i++)
        if (client[i].fd >= 0)
            dropclient(&client[i]);
    if (lfd >= 0)
    {   close(lfd);
        unlink(sockpath);
        lfd = -1;
    }
}

/*
 * ObsArgs - take --observe[=PATH] and --observe-paused[=PATH] out of the
 *           command line, so that the rest of it means what it meant
 *           before
 */
void ObsArgs(int *argc, char *argv[])
{   int i, j;

    for (i = j = 1; i < *argc; i++)
        if (!strcmp(argv[i], "--observe"))
            obson = true;
        else if (!strncmp(argv[i], "--observe=", 10))
        {   obson = true;
            tsnprintf(sockpath, sizeof sockpath, "%s", argv[i] + 10);
        }
        else if (!strcmp(argv[i], "--observe-paused"))
            obson = paused = true;
        else if (!strncmp(argv[i], "--observe-paused=", 17))
        {   obson = paused = true;
            tsnprintf(sockpath, sizeof sockpath, "%s", argv[i] + 17);
        }
        else
            argv[j++] = argv[i];
    argv[j] = nullptr;
    *argc = j;
}

/*
 * ObsStart - open the socket if --observe was given; 0 on success or when
 *            not asked for
 */
int ObsStart(void)
{   struct sockaddr_un sa = { .sun_family = AF_UNIX };
    int i;

    for (i = 0; i < OBS_MAXCLIENTS; i++)
        client[i].fd = -1;
    if (!obson)
        return 0;
    if (!sockpath[0])
    {   const char *rt = getenv("XDG_RUNTIME_DIR");
        char dir[sizeof sockpath];

        if (!rt || !*rt)
        {   tfprintf(stderr, "tierra: --observe needs XDG_RUNTIME_DIR "
                "or --observe=PATH\n");
            return -1;
        }
        tsnprintf(dir, sizeof dir, "%s/tierra", rt);
        if (mkdir(dir, 0700) && errno != EEXIST)
        {   tfprintf(stderr, "tierra: cannot create %s: %s\n", dir,
                strerror(errno));
            return -1;
        }
        tsnprintf(sockpath, sizeof sockpath, "%s/%d.sock", dir,
            (int)getpid());
    }
    if (strlen(sockpath) >= sizeof sa.sun_path)
    {   tfprintf(stderr, "tierra: observer socket path too long\n");
        return -1;
    }
    memcpy(sa.sun_path, sockpath, strlen(sockpath) + 1);
    unlink(sockpath);
    if ((lfd = socket(AF_UNIX, SOCK_SEQPACKET | SOCK_NONBLOCK |
        SOCK_CLOEXEC, 0)) < 0 ||
        bind(lfd, (struct sockaddr *)&sa, sizeof sa) ||
        listen(lfd, OBS_MAXCLIENTS))
    {   tfprintf(stderr, "tierra: observer socket %s: %s\n", sockpath,
            strerror(errno));
        if (lfd >= 0)
            close(lfd);
        lfd = -1;
        return -1;
    }
    atexit(obs_cleanup);
    nextpoll = instexe() + OBS_POLL_INSTR;
    return 0;
}

/*
 * ObsTick - called by life() before every slice; does nothing unless the
 *           observer is on
 */
void ObsTick(void)
{   uint64_t now;

    if (lfd < 0)
        return;
    now = instexe();
    if (stepping && now >= steptarget)
    {   stepping = false;
        paused = true;
        logcmd("step done");
        if (stepper)
        {   Buf b = { 0 };

            b32(&b, stepreq);
            b64(&b, now);
            ctrl(stepper, OBS_STEP_DONE, &b);
            free(b.p);
            stepper = nullptr;
        }
    }
    if (!paused && now < nextpoll)
        return;
    send_sizepop();
    send_births();
    send_events();
    service();
    while (paused && lfd >= 0)
    {   wait_events(200);
        service();
    }
    nextpoll = instexe() + OBS_POLL_INSTR;
}
