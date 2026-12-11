/* multisoup.c - one soup of a multi-soup run (Phase 7, model 7a)
 *
 * Started by tierra-multi with --soup=I --shm=NAME (multisoup.h). Without
 * these, every function here does nothing and draws no random number, so a
 * single soup runs exactly as before.
 *
 * - The seed of soup I comes from the run seed and I.
 * - The run is a number of epochs. In each, the soup runs its instruction
 *   budget (to the end of the slice that reaches it) and waits at the
 *   barrier; an empty soup ends its epoch at once. The "alive" parameter is
 *   not used.
 * - Island model: when a daughter becomes independent (divide, mode 2),
 *   with probability 1 / migrate[I] it emigrates to a linked soup chosen
 *   with this soup's RNG. Its memory is copied into the mailbox and the
 *   cell is reaped, as V6.02 did with an ejected daughter.
 * - After each barrier, the immigrants of the epoch are inserted in a fixed
 *   order, first by source soup and then in the order they were sent, each
 *   where this soup's RNG chooses; if the soup is full the reaper makes
 *   room, as for an inoculation.
 * - Model 7b, the network instructions of V6.02 on this transport (see the
 *   end of this file): getip, getipp/getippf, surf/surff, tpings, tpingr.
 * - The tournament (step A6, docs/tournament-sketch.md): every "every"
 *   epochs each soup publishes its tasks and agora uses of the round and
 *   its top genotypes; all soups score the round alike, and the loser is
 *   reseeded from the winner's genotypes.
 */

#include "license.h"
#include "tierra.h"
#include "globals.h"
#include "multisoup.h"

#include <fcntl.h>
#include <inttypes.h>
#include <sys/mman.h>
#include <unistd.h>

static MsShm *shm;
static int32_t me = -1;
static char shmname[256];
static uint32_t epoch;
static uint64_t epoch_end;
static bool done;
static bool stopreq;              /* MsRequestStop: end at the next epoch */
static uint64_t sent[MS_MAXSOUPS];   /* migrants mailed to each soup */
static uint64_t recvd[MS_MAXSOUPS];  /* and inserted from each soup */
static uint64_t tntasks;             /* tasks credited before the round */
static uint64_t tnuse[MS_MAXSOUPS];  /* uses of each soup's entries */
static uint32_t tnround;             /* rounds held */
static FILE *tnout;                  /* tournament.tsv */

static uint64_t instexe(void)
{   return (uint64_t)InstExe.m * 1000000u + (uint64_t)InstExe.i;
}

/*
 * MsArgs - take --soup=I and --shm=NAME out of the command line
 */
void MsArgs(int *argc, char *argv[])
{   int i, j;

    for (i = j = 1; i < *argc; i++)
        if (!strncmp(argv[i], "--soup=", 7))
            me = (int32_t)atoi(argv[i] + 7);
        else if (!strncmp(argv[i], "--shm=", 6))
            tsnprintf(shmname, sizeof shmname, "%s", argv[i] + 6);
        else
            argv[j++] = argv[i];
    argv[j] = nullptr;
    *argc = j;
}

/*
 * MsStart - attach to the run's shared memory; 0 on success or when this
 *           is not a multi-soup run
 */
int MsStart(void)
{   int fd;
    void *p;

    if (me < 0 && !shmname[0])
        return 0;
    if (me < 0 || !shmname[0])
    {   tfprintf(stderr, "tierra: --soup and --shm go together\n");
        return -1;
    }
    if ((fd = shm_open(shmname, O_RDWR, 0)) < 0)
    {   tfprintf(stderr, "tierra: cannot open %s: %s\n", shmname,
            strerror(errno));
        return -1;
    }
    p = mmap(nullptr, sizeof(MsShm), PROT_READ | PROT_WRITE, MAP_SHARED, fd,
        0);
    close(fd);
    if (p == MAP_FAILED)
    {   tfprintf(stderr, "tierra: cannot map %s\n", shmname);
        return -1;
    }
    shm = p;
    if (shm->magic != MS_MAGIC || (uint32_t)me >= shm->nsoups)
    {   tfprintf(stderr, "tierra: %s is not a run with soup %d\n", shmname,
            me);
        munmap(p, sizeof(MsShm));
        shm = nullptr;
        return -1;
    }
    AgoraConfigure(shm->agora.size, shm->agora.entries, shm->agora.promote,
        shm->agora.halflife, shm->agora.floor, shm->agora.sham != 0,
        shm->nsoups, (uint32_t)me);
    epoch = 0;
    epoch_end = shm->budget[me];
    shm->state[me].budget = shm->budget[me];
    return 0;
}

bool MsOn(void)
{   return shm != nullptr;
}

/* the agora's promotions of this epoch go to this slot (boundary) */
static MsAgPub *promo;

/* EcoPromote: publish code c of n instructions with hash h; 1 done, 0
 * the slot is full (next epoch), -1 it can never fit */
static int publish(const Instruction *c, int32_t n, uint32_t h)
{   uint32_t size = (uint32_t)n;

    if (8 + (size_t)size > MS_AGPUB)
        return -1;
    if (promo->used + 8 + (size_t)size > MS_AGPUB)
        return 0;
    memcpy(promo->data + promo->used, &size, 4);
    memcpy(promo->data + promo->used + 4, &h, 4);
    memcpy(promo->data + promo->used + 8, c, size);
    promo->used += 8 + size;
    promo->count++;
    return 1;
}

/*
 * MsAgoraStart - after the soup is set up (main): the agora's seeds and
 *                mirror (agora.c); nothing without an agora line
 */
void MsAgoraStart(void)
{   if (shm && AgoraOn)
        AgoraStart((const char (*)[32])shm->agora.seed, shm->agora.nseed);
    if (shm && shm->tourney.every && !WorldOn)
    {   tfprintf(stderr, "tierra: the tournament scores tasks: every soup "
            "needs world W\n");
        exit(1);
    }
}

/* MsTourneyOn - a tournament runs (tierra-multi's tournament line) */
bool MsTourneyOn(void)
{   return shm && shm->tourney.every;
}

/* MsTourneyUse - a cell of this soup used an agora entry of soup origin,
 *                the first time this epoch (ecology.c) */
void MsTourneyUse(uint32_t origin)
{   if (origin < MS_MAXSOUPS)
        tnuse[origin]++;
}

/*
 * MsWorldOffset - the WorldOffset that tierra-multi set for this soup
 *                 (soup option offset=N); false if none was set
 */
bool MsWorldOffset(int64_t *off)
{   if (!shm || !shm->setwoffset[me])
        return false;
    *off = shm->woffset[me];
    return true;
}

/*
 * MsMigration - for the observer: the number of soups (0 if this is not
 *               a multi-soup run), this soup's index and epoch, and the
 *               migrants mailed to and inserted from each soup so far
 */
uint32_t MsMigration(uint64_t *to, uint64_t *from, uint32_t *self,
    uint32_t *ep)
{   if (!shm)
        return 0;
    memcpy(to, sent, sizeof sent);
    memcpy(from, recvd, sizeof recvd);
    *self = (uint32_t)me;
    *ep = epoch;
    return shm->nsoups;
}

bool MsDone(void)
{   return done;
}

/*
 * MsRequestStop - a client asked to end the run (observer): every soup
 *                 stops at the end of the next epoch, together
 */
void MsRequestStop(void)
{   stopreq = true;
}

/*
 * MsSeed - the seed of this soup: the run seed mixed with the soup index
 */
void MsSeed(int32_t *seed)
{   uint32_t s;

    if (!shm)
        return;
    s = shm->seed * 2654435761u ^ ((uint32_t)me * 40503u + 0x9e3779b9u);
    s &= 0x7fffffffu;
    *seed = s ? (int32_t)s : 1;
}

/* copy n slots of the soup from a, wrapping at its end */
static void soup_copy(uint8_t *to, int32_t a, int32_t n)
{   int32_t i;

    for (i = 0; i < n; i++)
        to[i] = soup[ad(a + i)];
}

/*
 * MsEmigrate - at divide, mode 2: does daughter nc leave the soup? If so
 *              its memory is in the mailbox (or lost if the mailbox is
 *              full) and the caller reaps the cell
 */
bool MsEmigrate(Pcells nc)
{   uint32_t n = 0, k, to = 0, need;
    uint32_t nb[MS_MAXSOUPS];
    MsBox *b;

    if (!shm || !shm->migrate[me])
        return false;
    if (tlrand() % shm->migrate[me])
        return false;
    for (k = 0; k < shm->nsoups; k++)
        if (k != (uint32_t)me && shm->link[me][k])
            nb[n++] = k;
    if (!n)
        return false;
    to = nb[n > 1 ? tlrand() % n : 0];
    b = &shm->box[me][to][epoch & 1];
    need = 12 + (uint32_t)nc->mm.s;
    shm->state[me].emigrants++;
    if (nc->mm.s <= 0 || b->used + need > MS_BOX)
    {   b->lost++;
        shm->state[me].lost++;
        return true;
    }
    {   uint8_t *p = b->data + b->used;

        memcpy(p, &(uint32_t){ (uint32_t)nc->mm.s }, 4);
        memcpy(p + 4, &(uint32_t){ (uint32_t)nc->d.mg.p }, 4);
        memcpy(p + 8, &(uint32_t){ (uint32_t)nc->d.mg.s }, 4);
        soup_copy(p + 12, nc->mm.p, nc->mm.s);
    }
    b->used += need;
    b->count++;
    sent[to]++;
    return true;
}

/* insert one immigrant where this soup's RNG chooses */
static void immigrate(const uint8_t *g, uint32_t size, Mem mg, uint32_t from)
{   float rrpi = 1.0f;
    int32_t tmin = NumCellsMin, sad;
    Pcells cp;

    if (!size || size > (uint32_t)SoupSize)
        return;
    sad = (int32_t)(tlrand() % SoupSize);
    NumCellsMin = 0;
    /* the widest tolerance MemAlloc takes: near sad, wherever it fits */
    while (!(cp = Inject((FpInst)g, (int32_t)size, mg, sad, SoupSize - 1, 0,
        &rrpi, 1, from)))
        if (reaper(1, -1, REAP_SOUP_FULL))
            break;
    NumCellsMin = tmin;
    if (cp)
    {   cp->d.birthtime = (int32_t)tietime(NULL);   /* as for a daughter */
        shm->state[me].immigrants++;
        recvd[from]++;
    }
}

/* ---- model 7b: Ray's network instructions on this transport ---- */

#define TPINGREPTAG 1            /* mesg.x of V6.02 */
#define PINGDATA 11              /* int32 fields of TPingData */
#define RECORD (20 + 4 * PINGDATA)   /* the NET layout of WriteIOSToSoup */
#define STRICTIP 1               /* V6.02 default: an address must exist */

typedef struct
{   int32_t ipic;                /* next index into the node map, -1 new */
    int32_t ping;                /* soup a ping went to, -1 none */
    bool ready;                  /* a ping reply waits for tpingr */
    int32_t rnode;               /* its node */
    int32_t rdata[PINGDATA];
} MsCell;

static MsCell *mcell;
static int32_t nmcell;

static MsCell *cellinfo(Pcells cp)
{   int32_t k = (int32_t)cp->q.htis.a * CelArSiz + (int32_t)cp->q.htis.i,
        n = NumCelAr * CelArSiz, j;

    if (k >= nmcell)
    {   MsCell *x = realloc(mcell, (size_t)(n > k ? n : k + 1) *
            sizeof *mcell);

        if (!x)
            return nullptr;
        mcell = x;
        for (j = nmcell; j < (n > k ? n : k + 1); j++)
        {   mcell[j] = (MsCell){ .ipic = -1, .ping = -1 };
        }
        nmcell = n > k ? n : k + 1;
    }
    return &mcell[k];
}

/*
 * MsCellInit - a cell is (re)initialized: no cursor, no ping (InitCell)
 */
void MsCellInit(Pcells cp)
{   MsCell *m;

    if (shm && (m = cellinfo(cp)))
        *m = (MsCell){ .ipic = -1, .ping = -1 };
}

/* the node map of this soup: itself, then the soups it is linked to */
static uint32_t nodemap(uint32_t map[MS_MAXSOUPS])
{   uint32_t n = 0, k;

    map[n++] = (uint32_t)me;
    for (k = 0; k < shm->nsoups; k++)
        if (k != (uint32_t)me && shm->link[me][k])
            map[n++] = k;
    return n;
}

static int32_t hamming(uint32_t a, uint32_t b)
{   return __builtin_popcount(a ^ b);
}

/* ChooseIP of V6.02: the map index of node addr, exactly (strict) or the
 * nearest by Hamming distance, ties to the smaller xor; -1 if none */
static int32_t choose_ip(uint32_t addr, int strict)
{   uint32_t map[MS_MAXSOUPS], n = nodemap(map), i;
    int32_t best = -1, bd = 0;

    for (i = 0; i < n; i++)
    {   uint32_t node = map[i] + 1;
        int32_t d = hamming(addr, node);

        if (!d)
            return (int32_t)i;
        if (!strict && (best < 0 || d < bd || (d == bd &&
            (addr ^ node) < (addr ^ (map[best] + 1)))))
        {   best = (int32_t)i;
            bd = d;
        }
    }
    return strict ? -1 : best;
}

/* the next map index of a cell's cursor (ReadIPMap of V6.02); the first
 * call gives the local node */
static int32_t next_index(MsCell *m)
{   uint32_t map[MS_MAXSOUPS], n = nodemap(map);
    int32_t index;

    if (m->ipic < 0)
    {   index = 0;
        m->ipic = 1;
    }
    else
        index = m->ipic++;
    if (index >= (int32_t)n)
        index = 0;
    if (m->ipic >= (int32_t)n)
        m->ipic = 0;
    return index;
}

/* TPingData of V6.02 for soup s, from what it published at the barrier
 * of the epoch before the current one (pub slot (epoch - 1) & 1; zero
 * before the first barrier) */
static void pingdata(uint32_t s, int32_t d[PINGDATA])
{   static const MsPub none;
    const MsPub *st = epoch ? &shm->pub[s][(epoch - 1) & 1] : &none;

    d[0] = st->fecundavg;        /* FecundityAvg */
    d[1] = (int32_t)st->budget;  /* Speed: the instruction budget */
    d[2] = st->ncells;           /* NumCells */
    d[3] = st->ageavg;           /* AgeAvg */
    d[4] = st->soupsize;         /* SoupSize */
    d[5] = 0;                    /* TransitTime */
    d[6] = (int32_t)st->epoch;   /* Fresh */
    d[7] = (int32_t)st->epoch;   /* Time */
    d[8] = (int32_t)(st->inst / 1000000u);   /* InstExec */
    d[9] = 0;                    /* InstExecConnect */
    d[10] = 0;                   /* OS */
}

static void le32(uint8_t *p, int32_t v)
{   uint32_t u = (uint32_t)v;

    p[0] = (uint8_t)u;
    p[1] = (uint8_t)(u >> 8);
    p[2] = (uint8_t)(u >> 16);
    p[3] = (uint8_t)(u >> 24);
}

/* write a ping record into the soup at dest, as WriteIOSToSoup did in
 * V6.02 with the NET header (tag, node, port, ranID, length), but
 * little-endian on every host */
static void write_record(Pcells cp, int32_t dest, int32_t node,
    const int32_t d[PINGDATA])
{   uint8_t buf[RECORD];
    MemThrdAnaDat *mtad = &(cp->cell_thrdanadat);
    Pcells *clist = nullptr, hc;
    int32_t nclist = 0, i, tadr;

    le32(buf, TPINGREPTAG);
    le32(buf + 4, node);
    le32(buf + 8, 0);
    le32(buf + 12, 0);
    le32(buf + 16, 4 * PINGDATA);
    for (i = 0; i < PINGDATA; i++)
        le32(buf + 20 + 4 * i, d[i]);
    for (i = 0; i < RECORD; i++)
    {   uint8_t old;

        tadr = ad(dest + i);
        old = soup[tadr];
        soup[tadr] = buf[i];
        if (GeneBnker && soup[tadr] != old)
            MutBookeep(tadr, 1, &clist, &nclist);
        AllocSoupUpdEvent(mtad, -1, tadr);
    }
    CellMutBookeep(clist, nclist);
    is.oi32a = node;
    is.odstoffsettype = (uint8_t)WhoIs(&hc, dest, &(is.odstoffset));
}

/* getip - the node address of the cell's next map entry
 * is.dreg = register for the address */
void getip(void)
{   uint32_t map[MS_MAXSOUPS];
    MsCell *m;

    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
    if (!shm || !(m = cellinfo(ce)))
    {   ce->c.c->fl.E = 1;
        return;
    }
    nodemap(map);
    *(is.dreg) = (int32_t)map[next_index(m)] + 1;
}

/* getipp, getippf - write the ping data of the next map entry into the
 * soup; is.dreg = register with the address in the soup */
void getipp(void)
{   uint32_t map[MS_MAXSOUPS];
    int32_t d[PINGDATA], index;
    MsCell *m;

    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
    if (!shm || !(m = cellinfo(ce)))
    {   ce->c.c->fl.E = 1;
        return;
    }
    nodemap(map);
    index = next_index(m);
    pingdata(map[index], d);
    write_record(ce, *(is.dreg), (int32_t)map[index] + 1, d);
}

/* surf, surff (migrate) - send this cell to the soup of node is.sval; it
 * leaves this soup. As V6.02: not the last cells, nor a cell that never
 * reproduced; the local node is no move */
void migrate(void)
{   uint32_t map[MS_MAXSOUPS], to;
    int32_t index;
    MsBox *b;
    uint32_t need;

    if (!shm || NumCells <= NumCellsMin || !ce->d.fecundity)
    {   ce->c.c->fl.E = 1;
        return;
    }
    if ((index = choose_ip((uint32_t)is.sval, STRICTIP)) < 0)
    {   ce->c.c->fl.E = 1;
        return;
    }
    nodemap(map);
    to = map[index];
    if (to == (uint32_t)me)
        return;
    b = &shm->box[me][to][epoch & 1];
    need = 12 + (uint32_t)ce->mm.s;
    if (ce->mm.s <= 0 || b->used + need > MS_BOX)
    {   ce->c.c->fl.E = 1;       /* no room: as no bandwidth in V6.02 */
        return;
    }
    {   uint8_t *p = b->data + b->used;

        memcpy(p, &(uint32_t){ (uint32_t)ce->mm.s }, 4);
        memcpy(p + 4, &(uint32_t){ (uint32_t)ce->d.mg.p }, 4);
        memcpy(p + 8, &(uint32_t){ (uint32_t)ce->d.mg.s }, 4);
        soup_copy(p + 12, ce->mm.p, ce->mm.s);
    }
    b->used += need;
    b->count++;
    sent[to]++;
    shm->state[me].emigrants++;
    ce->c.c->fl.E = 0;
    is.oi32a = (int32_t)to + 1;
    GenExExe(is.oip);
    AllocThrdAnaEvent(&(ce->cell_thrdanadat));
    CellHalt = 1;
    ThrdAnaDatColl(1, 1, is.oip);
    ReapCell(ce, REAP_MIGRATE);
}

/*
 * MsDivideTarget - divide with an address, as in V6.02's network version,
 *                  for soups run with "netdivide": the soup index of node
 *                  addr (this soup: the daughter stays), -1 if addr is no
 *                  node (divide fails), -2 if not used here (not a
 *                  multi-soup run, netdivide off, or address 0)
 */
int32_t MsDivideTarget(int32_t addr)
{   uint32_t map[MS_MAXSOUPS];
    int32_t index;

    if (!shm || !shm->netdivide[me] || !addr)
        return -2;
    if ((index = choose_ip((uint32_t)addr, STRICTIP)) < 0)
        return -1;
    nodemap(map);
    return (int32_t)map[index];
}

/*
 * MsShipDaughter - send the new daughter nc to soup to (from
 *                  MsDivideTarget); false if to is this soup or the
 *                  mailbox is full, and the daughter stays
 */
bool MsShipDaughter(Pcells nc, int32_t to)
{   MsBox *b;
    uint32_t need;

    if (!shm || to < 0 || to == me)
        return false;
    b = &shm->box[me][to][epoch & 1];
    need = 12 + (uint32_t)nc->mm.s;
    if (nc->mm.s <= 0 || b->used + need > MS_BOX)
    {   b->lost++;
        shm->state[me].lost++;
        return false;
    }
    {   uint8_t *p = b->data + b->used;

        memcpy(p, &(uint32_t){ (uint32_t)nc->mm.s }, 4);
        memcpy(p + 4, &(uint32_t){ (uint32_t)nc->d.mg.p }, 4);
        memcpy(p + 8, &(uint32_t){ (uint32_t)nc->d.mg.s }, 4);
        soup_copy(p + 12, nc->mm.p, nc->mm.s);
    }
    b->used += need;
    b->count++;
    sent[to]++;
    shm->state[me].emigrants++;
    is.oi32a = to + 1;
    return true;
}

/* tpings (tpingsnd) - ping the soup of node is.sval; the reply comes after
 * the next barrier, with signal TPINGREPTAG */
void tpingsnd(void)
{   uint32_t map[MS_MAXSOUPS];
    int32_t index;
    MsCell *m;

    if (!shm || !(m = cellinfo(ce)) ||
        (index = choose_ip((uint32_t)is.sval, STRICTIP)) < 0)
    {   ce->c.c->fl.E = 1;
        return;
    }
    nodemap(map);
    if (map[index] != (uint32_t)me)
        m->ping = (int32_t)map[index];
    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
    if (issignal(TPINGREPTAG))
        ce->c.c->fl.E = 1;
}

/* tpingr (tpingrec) - write a received ping reply into the soup at
 * *(is.dreg) */
void tpingrec(void)
{   MsCell *m;

    ce->c.c->fl.S = ce->c.c->fl.Z = 0;
    if (!shm || !(m = cellinfo(ce)) || !m->ready)
    {   ce->c.c->fl.E = 1;
        return;
    }
    write_record(ce, *(is.dreg), m->rnode, m->rdata);
    m->ready = false;
    remsignal(TPINGREPTAG, ce);
    ce->c.c->fl.E = 0;
}

/* at the barrier: every ping sent in the epoch gets its reply, in the
 * order of the cells */
static void deliver_pings(void)
{   int32_t k;

    for (k = 0; k < nmcell; k++)
    {   MsCell *m = &mcell[k];
        Pcells cp;

        if (m->ping < 0)
            continue;
        cp = &cells[k / CelArSiz][k % CelArSiz];
        if (cp->ld)
        {   m->rnode = m->ping + 1;
            pingdata((uint32_t)m->ping, m->rdata);
            if (!m->ready)
                addsignal(TPINGREPTAG, cp);
            m->ready = true;
        }
        m->ping = -1;
    }
}

/* the tasks credited in the run */
static uint64_t tasks(void)
{   uint64_t n = 0;
    int t;

    for (t = 0; t < WORLD_NTASK; t++)
        n += ExpCount[EXP_TASK0 + t];
    return n;
}

typedef struct { uint32_t size, label, n, first; } TnGen;

static int bycell(const void *a, const void *b)
{   const TnGen *x = a, *y = b;

    if (x->size != y->size)
        return x->size < y->size ? -1 : 1;
    if (x->label != y->label)
        return x->label < y->label ? -1 : 1;
    return x->first < y->first ? -1 : x->first > y->first;
}

static int bypop(const void *a, const void *b)
{   const TnGen *x = a, *y = b;

    if (x->n != y->n)
        return x->n > y->n ? -1 : 1;
    if (x->size != y->size)
        return x->size < y->size ? -1 : 1;
    return x->label < y->label ? -1 : x->label > y->label;
}

/* publish this soup's top genotypes by population, as migrants: the code
 * of each is that of its first cell in the cell table */
static void tnpublish(MsBox *b)
{   TnGen *g = (TnGen *) calloc((size_t)NumCells + 1, sizeof *g);
    uint32_t n = 0, m = 0, k, a, i;

    b->used = b->count = b->lost = 0;
    if (!g)
        return;
    for (a = 0; a < (uint32_t)NumCelAr; a++)
        for (i = 0; i < (uint32_t)CelArSiz; i++)
        {   Pcells cp = &cells[a][i];

            if (!cp->ld || EcoIsArt(cp) || cp->mm.s <= 0 ||
                n == (uint32_t)NumCells)
                continue;
            g[n++] = (TnGen){ (uint32_t)cp->d.gen.size,
                (uint32_t)(uint8_t)cp->d.gen.label[0] << 16 |
                (uint32_t)(uint8_t)cp->d.gen.label[1] << 8 |
                (uint32_t)(uint8_t)cp->d.gen.label[2], 1,
                a * (uint32_t)CelArSiz + i };
        }
    qsort(g, n, sizeof *g, bycell);
    for (k = 0; k < n; k++)         /* one entry per genotype */
        if (m && g[m - 1].size == g[k].size && g[m - 1].label == g[k].label)
            g[m - 1].n++;
        else
            g[m++] = g[k];
    qsort(g, m, sizeof *g, bypop);
    for (k = 0; k < m && b->count < shm->tourney.top; k++)
    {   Pcells cp = &cells[g[k].first / CelArSiz][g[k].first % CelArSiz];
        uint32_t need = 12 + (uint32_t)cp->mm.s;
        uint8_t *q = b->data + b->used;

        if (b->used + need > MS_BOX)
        {   b->lost++;
            continue;
        }
        memcpy(q, &(uint32_t){ (uint32_t)cp->mm.s }, 4);
        memcpy(q + 4, &(uint32_t){ (uint32_t)cp->d.mg.p }, 4);
        memcpy(q + 8, &(uint32_t){ (uint32_t)cp->d.mg.s }, 4);
        soup_copy(q + 12, cp->mm.p, cp->mm.s);
        b->used += need;
        b->count++;
    }
    free(g);
}

/* the migrants of box b, in order, each inserted n times */
static void insert_box(const MsBox *b, uint32_t from, uint32_t n)
{   uint32_t off = 0, k, c;

    for (k = 0; k < b->count && off + 12 <= b->used; k++)
    {   uint32_t size, mp, ms;
        Mem mg;

        memcpy(&size, b->data + off, 4);
        memcpy(&mp, b->data + off + 4, 4);
        memcpy(&ms, b->data + off + 8, 4);
        if (off + 12 + size > b->used)
            break;
        mg.p = (int32_t)mp;
        mg.s = (int32_t)ms;
        for (c = 0; c < n; c++)
            immigrate(b->data + off + 12, size, mg, from);
        off += 12 + size;
    }
}

/* a round of the tournament, after the barrier: the same scores, winner
 * and loser in every soup; the loser dies and is reseeded from the
 * winner's top genotypes (docs/tournament-sketch.md) */
static void tnround_end(uint32_t p)
{   uint32_t n = shm->nsoups, i, j, w = 0, l = 0, sent;
    uint64_t v[MS_MAXSOUPS], vt = 0;
    unsigned __int128 key[MS_MAXSOUPS];

    for (i = 0; i < n; i++)
    {   v[i] = 0;
        for (j = 0; j < n; j++)
            if (j != i)
                v[i] += shm->tnpub[j][p].uses[i];
        vt += v[i];
    }
    /* score(i) = T(i) (1 + V(i) / vt), compared as T(i) (vt + V(i)) */
    for (i = 0; i < n; i++)
    {   key[i] = (unsigned __int128)shm->tnpub[i][p].tasks *
            (vt ? vt + v[i] : 1);
        if (key[i] > key[w])
            w = i;              /* ties: the lowest index wins */
        if (key[i] <= key[l])
            l = i;              /* ties: the highest index loses */
    }
    if (key[w] == key[l])       /* all equal: no replacement */
        w = l = n;
    sent = w < n ? shm->top[w][p].count * shm->tourney.copies : 0;
    tnround++;
    if (!tnout && (tnout = fopen("tournament.tsv", "w")))
    {   fprintf(tnout, "round\tepoch\twinner\tloser\tsent\tuses");
        for (i = 0; i < n; i++)
            fprintf(tnout, "\ttasks_%u\tuses_%u", i, i);
        fprintf(tnout, "\n");
    }
    if (tnout)
    {   fprintf(tnout, "%u\t%u\t", tnround, epoch + 1);
        if (w < n)
            fprintf(tnout, "%u\t%u", w, l);
        else
            fprintf(tnout, "-\t-");
        fprintf(tnout, "\t%u\t%" PRIu64, sent, vt);
        for (i = 0; i < n; i++)
            fprintf(tnout, "\t%" PRIu64 "\t%" PRIu64,
                shm->tnpub[i][p].tasks, v[i]);
        fprintf(tnout, "\n");
        fflush(tnout);
    }
    if (l == (uint32_t)me && !shm->tourney.sham)
    {   while (NumCells)        /* every cell dies; the last one clears
                                   the soup (bookeep.c) */
            ReapCell(TopReap, REAP_TOURNAMENT);
        insert_box(&shm->top[w][p], w, shm->tourney.copies);
    }
}

static void boundary(void)
{   uint32_t p = epoch & 1, from;
    MsState *st = &shm->state[me];
    bool round = shm->tourney.every && (epoch + 1) % shm->tourney.every == 0;

    st->inst = instexe();
    st->ncells = NumCells;
    st->avgsize = AverageSize;
    shm->pub[me][p] = (MsPub){ .inst = st->inst, .epoch = epoch + 1,
        .ncells = NumCells, .budget = shm->budget[me],
        .fecundavg = (int32_t)FecundityAvg, .ageavg = AgeAvg,
        .soupsize = SoupSize, .stop = stopreq };
    if (AgoraOn)    /* agora.c: uses, promotions, the self-check */
    {   promo = &shm->agpub[me][p];
        promo->nuses = (uint32_t)AgoraUses(promo->uses, MS_AGMAX);
        promo->count = promo->used = 0;
        EcoPromote(publish);
        shm->aghash[me][p] = AgoraHash();
    }
    if (round)      /* the tournament: this soup's round */
    {   uint64_t t = tasks();

        shm->tnpub[me][p].tasks = t - tntasks;
        tntasks = t;
        memcpy(shm->tnpub[me][p].uses, tnuse, sizeof tnuse);
        memset(tnuse, 0, sizeof tnuse);
        tnpublish(&shm->top[me][p]);
    }
    pthread_barrier_wait(&shm->barrier);
    if (AgoraOn)
    {   const MsAgPub *pubs[MS_MAXSOUPS];
        uint32_t k;

        for (k = 0; k < shm->nsoups; k++)
        {   if (shm->aghash[k][p] != shm->aghash[me][p])
                AgoraMismatch();
            pubs[k] = &shm->agpub[k][p];
        }
        AgoraUpdate(pubs, shm->nsoups, epoch + 1);
        AgoraEpoch();
    }
    EcoEpoch();     /* ecology.c: AD14 counts every use again */
    if (round)
        tnround_end(p);
    for (from = 0; from < shm->nsoups; from++)
    {   MsBox *b = &shm->box[from][me][p];

        insert_box(b, from, 1);
        b->used = b->count = 0;
    }
    epoch++;                    /* the replies see this boundary's data */
    deliver_pings();
    st->epoch = epoch;
    /* a stop asked of any soup ends every soup at this same epoch: all
     * read the same published slot */
    {   uint32_t k;

        for (k = 0; k < shm->nsoups; k++)
            if (shm->pub[k][p].stop)
                done = true;
    }
    if (done)
        st->done = 1;
    if (epoch >= shm->epochs)
    {   done = true;
        st->done = 1;
    }
    epoch_end = instexe() + shm->budget[me];
}

/*
 * MsTick - called by life() before every slice: end the epoch when its
 *          budget is spent (or the soup is empty)
 */
void MsTick(void)
{   if (!shm || done)
        return;
    if (instexe() < epoch_end && NumCells)
        return;
    boundary();
}
