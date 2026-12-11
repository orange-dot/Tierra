/*
 * ecology.c - ecology E: threads and colonies, artifacts, take and try
 *
 * docs/ecology-sketch.md is the design; docs/ecology-plan.md the plan.
 * E is on when the opcode map names divc, lay, take or try (EcoInit,
 * called by ExpInit after WorldInit), and it requires world W. With E off
 * nothing here runs: every hook in older code is behind EcoOn.
 *
 * The per-cell state lives in a side table, as world W's does (world.c):
 * struct cell keeps its layout, which core_out fixes. Cells never move
 * between array slots, so the table is indexed by the slot,
 * a * CelArSiz + i, and grows as needed. A record is valid for a live
 * record only: GetFreeCell rewrites it for every new cell (EcoBirth), and
 * the checkpoint keeps the records of live records (section 13 of the
 * design).
 *
 * Step E1: the mode, the table, the parameters, the counters and the
 * checkpoint section. Step E3: colonies (divc, the reaper entry of a
 * colony, its death, the founder's laziness; design sections 6 and 7).
 * Step E4: artifacts (lay, their reaper entries and uses; sections 8 and
 * 9), with the layer's gain (step E4b). Step E5: take (section 10).
 * Step E6: try, a trial of code in a sandbox (section 11).
 *
 * Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
 * all of it, under the terms of the Tierra license in tierra/license.h.
 */

#include "license.h"
#include "tierra.h"
#include "globals.h"
#include "observer_proto.h"

bool EcoOn;                 /* the map names divc, lay, take or try */
bool EcoColonies;           /* the map names divc without flag N */
bool EcoArtifacts;          /* the map names lay without flag N */
int32_t ColonyMax = 8;      /* members per colony, founder included */
int32_t TakeMax = 32;       /* instructions per take */
int32_t TryMax = 64;        /* steps per try */
int32_t ArtDiscount = 0;    /* ED38: an instruction in an artifact costs
                               only every ArtDiscount-th; 0 or 1: off */
int32_t ArtUseDown = 1;     /* AD13: places a use moves an artifact down
                               the reaper queue (ED13: 1) */
int32_t ArtUseOnce = 0;     /* AD14: a use counts once per cell, artifact
                               and epoch, and running on from one artifact
                               into the next is none; multi-soup runs */

/* AD14: the (artifact, cell) pairs that used an artifact this epoch, an
 * open-addressed set of keys artifact << 32 | cell id (0 empty) */
typedef struct { uint64_t *set; uint32_t cap, num; } UseSet;
static UseSet onceset;      /* AD14: the uses of the epoch */
static UseSet tnset;        /* the tournament's: agora entries only */
int32_t MaxCellSize = 0;    /* ED39: mal refuses a daughter larger; 0 off */
int32_t RamSize = 0;        /* A7 (docs/ram-sketch.md): slots of RAM, the
                               block before the agora's; 0 off */
int32_t RamDiscount = 4;    /* A7: an instruction in RAM costs only every
                               RamDiscount-th; 0 and 1 off */
static uint64_t ramin, ramout, ramskip, ramexe;     /* A7's counters */

static ECell *ec;           /* the side table */
static size_t ecn;          /* its length in records */
static uint32_t colserial;  /* serial numbers given to colonies */
static uint32_t artserial;  /* serial numbers given to artifacts */
static int32_t members;     /* live colony members that are not founders:
                               cells outside the reaper queue */
static bool reaping;        /* inside EcoReapColony */
bool EcoDivc;               /* divide runs for divc */
bool EcoQuiet;              /* InitCell draws no RanID (artifact records) */
static int32_t *amap;       /* per soup slot: artifact record slot + 1 */
static int32_t artnum;      /* live artifact records */
static uint32_t cellserial; /* the last cell identity given (ED29) */
static int32_t agnum;       /* live agora records (agora.c) */

/* the cell of slot k, and the slot of cell cp */
static Pcells slotcell(uint32_t k)
{   return &cells[k / (uint32_t)CelArSiz][k % (uint32_t)CelArSiz];
}

static uint32_t slotof(Pcells cp)
{   return cp->q.htis.a * (uint32_t)CelArSiz + cp->q.htis.i;
}

static void efail(const char *what)
{   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "Tierra ecology: %s", what);
    porterrmsg(624, (char *)(&(Fbuf[0])), 1);
}

/*
 * EcoInit - after the map is loaded (ExpInit, after WorldInit): turn E
 *           on if the map names divc, lay, take or try, and check the
 *           parameters
 */
void EcoInit(void)
{   int32_t i;

    EcoOn = EcoColonies = EcoArtifacts = false;
    if (!id)
        return;
    for (i = 0; i < InstNum; i++)
        switch (id[i].mnid)
        {   case MN_divc:
                EcoOn = true;
                if (!id[i].idf.N)
                    EcoColonies = true;
                break;
            case MN_lay:
                EcoOn = true;
                if (!id[i].idf.N)
                    EcoArtifacts = true;
                break;
            case MN_take:
            case MN_try:
                EcoOn = true;
                break;
            default:
                break;
        }
    if (RamSize < 0 || RamDiscount < 0)
        efail("RamSize and RamDiscount must not be negative");
    if (RamSize && !EcoArtifacts)
        efail("RamSize holds artifacts: the map must name lay");
    if (RamSize && RamSize + AgoraReserved() >= SoupSize)
        efail("RamSize leaves no soup");
    if (!EcoOn)
        return;
    if (!WorldOn)
        efail("divc, lay, take and try need world W (inp, out)");
    if (ColonyMax < 1 || ColonyMax > ECO_MEMBERS)
        efail("ColonyMax must lie in 1..16");
    if (TakeMax < 1 || TakeMax > 126)
        efail("TakeMax must lie in 1..126");
    if (TryMax < 1 || TryMax > 126)
        efail("TryMax must lie in 1..126");
    if (ArtDiscount < 0)
        efail("ArtDiscount must not be negative");
    if (ArtUseDown < 0)
        efail("ArtUseDown must not be negative");
    if (ArtUseOnce && !MsOn())
        efail("ArtUseOnce counts by epoch: a multi-soup run only");
    if (MaxCellSize < 0)
        efail("MaxCellSize must not be negative");
}

/*
 * EcoArtFree - ED38: the instruction at ip, inside an artifact, costs
 *              nothing (FetchDecode), except on every ArtDiscount-th
 *              instruction of the soup by InstExe, so that a loop in an
 *              artifact still ends its slice
 */
bool EcoArtFree(int32_t ip)
{   if (RamSize && EcoRamIn(ip))     /* A7: RamDiscount in RAM */
    {   ramexe++;
        return RamDiscount > 1 && amap && amap[ad(ip)] &&
            InstExe.i % RamDiscount != 0;
    }
    return ArtDiscount > 1 && amap && amap[ad(ip)] &&
        InstExe.i % ArtDiscount != 0;
}

/* ---- RAM (step A7, docs/ram-sketch.md) ---- */

/* the first slot of RAM */
static int32_t rambase(void)
{   return SoupSize - AgoraReserved() - RamSize;
}

/* EcoRamIn - is soup address a in RAM? */
bool EcoRamIn(int32_t a)
{   return RamSize > 0 && a >= rambase() && a < rambase() + RamSize;
}

/*
 * EcoRamFind - AD22: a search found no complement of the template of s
 *              instructions at o within its limit: the first address in
 *              RAM, from its start, where it starts wholly inside one
 *              artifact, or -1
 */
int32_t EcoRamFind(int32_t o, int32_t s)
{   int32_t a, end, i;

    if (!RamSize || !amap || s < 1)
        return -1;
    for (i = 0; i < s; i++)
        if (soup[ad(o + i)] != Nop0 && soup[ad(o + i)] != Nop1)
            return -1;
    end = rambase() + RamSize - s;
    for (a = rambase(); a <= end; a++)
    {   if (!amap[a] || amap[a + s - 1] != amap[a])
            continue;
        for (i = 0; i < s && soup[ad(o + i)] + soup[a + i] == NopS; i++)
            ;
        if (i == s)
            return a;
    }
    return -1;
}

/* EcoRamReserved - MemInit: the slots of RAM, kept out of the tree */
int32_t EcoRamReserved(void)
{   return RamSize > 0 ? RamSize : 0;
}

/*
 * EcoCell - the record of slot (a, i), or nullptr if the table does not
 *           reach it; EcoCellNew grows the table to reach it
 */
ECell *EcoCell(uint32_t a, uint32_t i)
{   size_t k = (size_t)a * (size_t)CelArSiz + i;

    return k < ecn ? &ec[k] : nullptr;
}

ECell *EcoCellNew(uint32_t a, uint32_t i)
{   size_t k = (size_t)a * (size_t)CelArSiz + i, n;

    if (k >= ecn)
    {   n = ecn ? ecn : 1024;
        while (n <= k)
            n *= 2;
        ec = (ECell *) realloc(ec, n * sizeof(ECell));
        if (!ec)
            efail("out of memory for the cell table");
        memset(ec + ecn, 0, (n - ecn) * sizeof(ECell));
        ecn = n;
    }
    return &ec[k];
}

/*
 * EcoBirth - a cell comes to life in slot (a, i) (GetFreeCell): it is a
 *            cell, and with colonies the founder of a colony of one
 */
void EcoBirth(uint32_t a, uint32_t i)
{   ECell *e;
    uint32_t k = a * (uint32_t)CelArSiz + i;

    if (!EcoOn)
        return;
    e = EcoCellNew(a, i);
    memset(e, 0, sizeof *e);
    e->kind = ECO_CELL;
    e->id = ++cellserial;
    if (EcoColonies)
    {   e->colony = k + 1;
        e->nmem = 1;
        e->mem[0] = k;
        e->serial = ++colserial;
    }
}

/*
 * EcoReset - every record was cleared (the soup died, ReapBookeep)
 */
void EcoReset(void)
{   if (RamSize)    /* A7: its artifacts died with the soup */
        InitDeadMem(rambase(), RamSize, DeadMemInit);
    if (ec)
        memset(ec, 0, ecn * sizeof(ECell));
    members = 0;
    artnum = 0;
    agnum = 0;
    if (amap)
        memset(amap, 0, (size_t)SoupSize * sizeof *amap);
}

/* the record of cell cp, or nullptr */
ECell *EcoOf(Pcells cp)
{   ECell *e = EcoCell(cp->q.htis.a, cp->q.htis.i);

    return e && e->kind ? e : nullptr;
}

/* the colony record (its founder's) of cell cp, or nullptr */
ECell *EcoColonyOf(Pcells cp)
{   ECell *e = EcoOf(cp);
    uint32_t f;

    if (!e || e->kind != ECO_CELL || !e->colony)
        return nullptr;
    f = e->colony - 1;
    return EcoCell(f / (uint32_t)CelArSiz, f % (uint32_t)CelArSiz);
}

/*
 * EcoEntry - the reaper entry of cell cp: the founder of its colony; cp
 *            itself for a colony of one, or with colonies off
 */
Pcells EcoEntry(Pcells cp)
{   ECell *e;

    if (!EcoColonies || !(e = EcoOf(cp)) || e->kind != ECO_CELL ||
        !e->colony || e->colony == slotof(cp) + 1)
        return cp;
    return slotcell(e->colony - 1);
}

/* a member that is not the founder: outside the reaper queue, never
 * checked for laziness */
bool EcoMember(Pcells cp)
{   return EcoColonies && EcoEntry(cp) != cp;
}

/* the entries of the reaper queue (design section 7) */
int32_t EcoReapLen(void)
{   return NumCells - members + artnum;
}

/* live artifact records (GetFreeCell: cell records in use besides
 * NumCells) */
int32_t EcoArtNum(void)
{   return artnum + agnum;
}

/* is record cp an artifact? (loops over cell records skip them) */
bool EcoIsArt(Pcells cp)
{   ECell *e;

    return EcoArtifacts && (e = EcoCell(cp->q.htis.a, cp->q.htis.i)) &&
        e->kind == ECO_ARTIFACT;
}

/* the error count of a reaper entry: the sum over its colony (ED25) */
static int64_t errors(Pcells cp)
{   ECell *e = EcoColonies ? EcoOf(cp) : nullptr;
    int64_t n = 0;
    int k;

    if (!e || e->kind != ECO_CELL || e->nmem < 2 ||
        e->colony != slotof(cp) + 1)
        return cp->d.flags;
    for (k = 0; k < e->nmem; k++)
        n += slotcell(e->mem[k])->d.flags;
    return n;
}

/*
 * EcoUpRpr, EcoDownRpr - UpRprIf and DownReperIf for the entry of cell
 *                        cp, by the error counts of the entries (ED7):
 *                        an error of cp moves it up (SystemWork), mal
 *                        and divisions move it down
 */
void EcoUpRpr(Pcells cp)
{   Pcells f = EcoEntry(cp);

    if (f->d.dm)
        return;
    if (errors(f) >= errors(&cells[f->q.p_reap.a][f->q.p_reap.i]))
        UpReaper(f);
}

void EcoDownRpr(Pcells cp)
{   Pcells f = EcoEntry(cp);

    if (errors(f) <= errors(&cells[f->q.n_reap.a][f->q.n_reap.i]))
        DownReaper(f);
}

/* V6.02's test of reaper(): a block of cell cp lies within [ll, ul] */
static bool near1(Pcells cp, int32_t ll, int32_t ul)
{   if (cp->md.s)
        return !((((cp->mm.p + cp->mm.s) < ll) || (cp->mm.p > ul))
            && (((cp->md.p + cp->md.s) < ll) || (cp->md.p > ul)));
    return !(((cp->mm.p + cp->mm.s) < ll) || (cp->mm.p > ul));
}

/*
 * EcoNear - reaper() with MalReapTol: a block of any member of the
 *           entry cr lies within [ll, ul]
 */
bool EcoNear(Pcells cr, int32_t ll, int32_t ul)
{   ECell *e = EcoColonies ? EcoOf(cr) : nullptr;
    int k;

    if (!e || e->kind != ECO_CELL || e->nmem < 2 ||
        e->colony != slotof(cr) + 1)
        return near1(cr, ll, ul);
    for (k = 0; k < e->nmem; k++)
        if (near1(slotcell(e->mem[k]), ll, ul))
            return true;
    return false;
}

/*
 * EcoReapColony - ReapCell of a cell in a colony of two or more reaps
 *                 the whole colony (ED7): the members in the order of
 *                 joining, then the founder, and the executing cell
 *                 last, so that V6.02's handling of reaping it happens
 *                 once, with the others gone. Returns false for any
 *                 other cell (ReapCell goes on as V6.02).
 */
bool EcoReapColony(Pcells cr, int32_t code)
{   ECell *f;
    Pcells fc, cc = ce, m;
    uint32_t mem[ECO_MEMBERS];
    int n, k;
    bool last = false;

    if (reaping || !EcoColonies || !(f = EcoColonyOf(cr)) || f->nmem < 2)
        return false;
    fc = EcoEntry(cr);
    n = f->nmem;
    memcpy(mem, f->mem, (size_t)n * sizeof mem[0]);
    ExpCount[EXP_COLDEATH]++;
    ExpCount[EXP_COLDEAD] += (uint64_t)n;
    if (ObsEcoWanted())
        ObsEco(OBS_ECO_COLDIED, f->serial, (uint32_t)n, f->uni,
            (uint32_t)code, (uint32_t)fc->mm.p);
    reaping = true;
    for (k = 1; k < n; k++)
    {   m = slotcell(mem[k]);
        if (m == cc)
        {   last = true;
            continue;
        }
        members--;
        ReapCell(m, code);
    }
    if (fc == cc)
        last = true;
    else
        ReapCell(fc, code);
    if (last)
    {   if (cc != fc)
            members--;
        ReapCell(cc, code);
    }
    reaping = false;
    return true;
}

/* the lazy check of SlicerQueue: a member is never checked (ED8) */
bool EcoLazyExempt(Pcells cp)
{   return EcoMember(cp);
}

/*
 * EcoJoins - divide, case 2: will the daughter of cell cp join its
 *            colony? Only for divc, with colonies, in a colony with room
 */
bool EcoJoins(Pcells cp)
{   ECell *f;

    return EcoDivc && EcoColonies && (f = EcoColonyOf(cp)) &&
        f->nmem < ColonyMax;
}

/*
 * EcoDivided - cell cp divided (divide, case 2) and nc is the daughter;
 *              join: she joins cp's colony (EcoJoins said so before she
 *              entered the queues)
 */
void EcoDivided(Pcells cp, Pcells nc, bool join)
{   Pcells fc;
    ECell *f, *d;

    if (EcoDivc)
    {   ExpCount[EXP_DIVC]++;
        if (EcoColonies)
            ExpCount[join ? EXP_DIVCJOIN : EXP_DIVCFULL]++;
    }
    if (!EcoColonies)
        return;
    fc = EcoEntry(cp);
    if (fc != cp)           /* the colony reproduced: the founder is not
                               lazy (ED21) */
        fc->d.repinst = 0;
    if (!join)
        return;
    f = EcoColonyOf(cp);
    d = EcoOf(nc);
    colserial--;            /* EcoBirth gave her a colony of her own */
    d->colony = f->colony;
    d->nmem = 0;
    d->uni = 0;
    d->serial = 0;
    f->mem[f->nmem++] = slotof(nc);
    members++;
    if (ObsEcoWanted())
        ObsEco(OBS_ECO_JOINED, f->serial, f->colony - 1, slotof(nc),
            (uint32_t)nc->mm.p, (uint32_t)nc->mm.s);
}

/* the tasks of the cell's colony: the union, or the cell's own tasks */
uint16_t EcoTasks(Pcells cp)
{   WCell *w = WorldCell(cp->q.htis.a, cp->q.htis.i);
    ECell *f = EcoColonies ? EcoColonyOf(cp) : nullptr;

    if (f)
        return f->uni;
    return w && w->used ? w->done : 0;
}

/*
 * EcoTaskGains - with task pools (world.c, ED38): per task the largest
 *                gain, in thousandths, among the members of cp's colony
 *                who did it, or cp's own gains outside a colony
 */
void EcoTaskGains(Pcells cp, uint32_t g[WORLD_NTASK])
{   ECell *f = EcoColonyOf(cp);
    WCell *w;
    uint32_t n, k, v;
    int t;

    n = f ? f->nmem : 1;
    for (k = 0; k < n; k++)
    {   Pcells mp = f ? slotcell(f->mem[k]) : cp;

        if (!(w = WorldCell(mp->q.htis.a, mp->q.htis.i)) || !w->used)
            continue;
        for (t = 0; t < WORLD_NTASK; t++)
            if ((w->done & (1u << t)) && (v = WorldGain(w, t)) > g[t])
                g[t] = v;
    }
}

/*
 * EcoCredit - cell cp was credited the tasks got (out): they join the
 *             union of its colony
 */
void EcoCredit(Pcells cp, uint32_t got)
{   ECell *f;

    if (!EcoColonies || !got || !(f = EcoColonyOf(cp)))
        return;
    f->uni |= (uint16_t)got;
}

/*
 * EcoSummary - colonies of two or more and their members, artifacts and
 *              their memory (the observer's WORLD frame; reads only)
 */
void EcoSummary(uint32_t *colonies, uint32_t *members, uint32_t *artifacts,
    uint32_t *artmem)
{   int32_t i, j;
    ECell *e;

    *colonies = *members = *artifacts = *artmem = 0;
    for (i = 0; i < NumCelAr; i++)
        for (j = 0; j < CelArSiz; j++)
            if (cells[i][j].ld && (e = EcoCell((uint32_t)i, (uint32_t)j)))
            {   if (e->kind == ECO_ARTIFACT && e->agora)
                    continue;       /* the agora's (agora.c) */
                if (e->kind == ECO_ARTIFACT)
                {   (*artifacts)++;
                    *artmem += (uint32_t)cells[i][j].mm.s;
                }
                else if (e->kind == ECO_CELL && e->nmem >= 2 &&
                    e->colony == (uint32_t)(i * CelArSiz + j) + 1)
                {   (*colonies)++;
                    *members += e->nmem;
                }
            }
}

/* ---- instructions (map entries in soup_in.h) ---- */

/*
 * divc - divide, with the daughter joining the mother's colony (design
 *        section 6): mode 2 and eject address 0, so it never ships a
 *        daughter; with registers copied (no flag C). The sham, and divc
 *        in a full colony, act as divide.
 */
void divc(void)
{   is.mode = 2;
    is.sval = 0;
    EcoDivc = true;
    divide();
    EcoDivc = false;
}

void divcsham(void)
{   divc();
}

/* ---- artifacts (design sections 8 and 9) ---- */

static void amap_set(Pcells ar, int32_t v)
{   int32_t k;

    if (!amap)
    {   amap = (int32_t *) calloc((size_t)SoupSize, sizeof *amap);
        if (!amap)
            efail("out of memory for the artifact map");
    }
    for (k = 0; k < ar->mm.s; k++)
        amap[ad(ar->mm.p + k)] = v;
}

/* FNV-1a 32 of the code of a block */
static uint32_t codehash(Mem m)
{   uint32_t h = 2166136261u;
    int32_t k;

    for (k = 0; k < m.s; k++)
    {   h ^= (uint8_t)soup[ad(m.p + k)];
        h *= 16777619u;
    }
    return h;
}

/*
 * artrecord - a free cell record for an artifact, as GetFreeCell finds
 *             one, but outside NumCells and without draws: no world
 *             inputs, no colony, no RanID (EcoQuiet)
 */
static Pcells artrecord(void)
{   int32_t i, j = 0;
    Pcells fc = nullptr;
    WCell *w;

    if (NumCells + artnum + agnum + 1 > CellsSize - 2)
        CheckCells();
    for (i = 0; i < NumCelAr && !fc; i++)
        for (j = 0; j < CelArSiz; j++)
            if (!cells[i][j].ld)
            {   fc = &cells[i][j];
                break;
            }
    if (!fc)
        efail("no free cell record for an artifact");
    EcoQuiet = true;
    InitCell((int32_t)fc->q.htis.a, (int32_t)fc->q.htis.i, fc);
    EcoQuiet = false;
    if ((w = WorldCell(fc->q.htis.a, fc->q.htis.i)))
        w->used = 0;    /* a former cell's inputs; the WRLD record skips it */
    return fc;
}

typedef struct { int32_t p, s; } RamUse;

static int byplace(const void *a, const void *b)
{   const RamUse *x = a, *y = b;

    return x->p < y->p ? -1 : x->p > y->p;
}

/* the first place in RAM where n slots are free (first fit), or -1; the
 * places taken come from the artifact records */
static int32_t ramfit(int32_t n)
{   RamUse *u = (RamUse *) calloc((size_t)artnum + 1, sizeof *u);
    int32_t m = 0, i, j, at = rambase(), k;

    if (!u)
        efail("out of memory for RAM's places");
    for (i = 0; i < NumCelAr; i++)
        for (j = 0; j < CelArSiz; j++)
        {   Pcells cp = &cells[i][j];
            ECell *e;

            if (cp->ld && (e = EcoOf(cp)) && e->kind == ECO_ARTIFACT &&
                !e->agora && EcoRamIn(cp->mm.p) && m < artnum)
                u[m++] = (RamUse){ cp->mm.p, cp->mm.s };
        }
    qsort(u, (size_t)m, sizeof *u, byplace);
    for (k = 0; k <= m; k++)
    {   int32_t end = k < m ? u[k].p : rambase() + RamSize;

        if (end - at >= n)
            break;
        if (k < m)
            at = u[k].p + u[k].s;
    }
    free(u);
    return k <= m ? at : -1;
}

/* the least recently used artifact in RAM (ties: the lowest serial), or
 * nullptr */
static Pcells ramlru(void)
{   Pcells best = nullptr;
    ECell *b = nullptr;
    int32_t i, j;

    for (i = 0; i < NumCelAr; i++)
        for (j = 0; j < CelArSiz; j++)
        {   Pcells cp = &cells[i][j];
            ECell *e;

            if (cp->ld && (e = EcoOf(cp)) && e->kind == ECO_ARTIFACT &&
                !e->agora && EcoRamIn(cp->mm.p) && (!b ||
                e->lastuse < b->lastuse || (e->lastuse == b->lastuse &&
                e->serial < b->serial)))
            {   best = cp;
                b = e;
            }
        }
    return best;
}

/* a new artifact ar moves into RAM (A7): first fit, the least recently
 * used leave (and die, AD21) until it fits; one larger than RAM stays */
static void ramplace(Pcells ar, int32_t slot)
{   int32_t n = ar->mm.s, at, k;
    Pcells v;

    if (n > RamSize)
    {   ramskip++;
        return;
    }
    while ((at = ramfit(n)) < 0)
    {   if (!(v = ramlru()))
            efail("RAM is empty and the artifact does not fit");
        ramout++;
        EcoReapArtifact(v);
    }
    for (k = 0; k < n; k++)
        soup[at + k] = soup[ad(ar->mm.p + k)];
    amap_set(ar, 0);
    MemDealloc(ar->mm.p, n);
    InitDeadMem(ar->mm.p, n, DeadMemInit);
    ar->mm.p = at;
    ar->d.genome = soup + at;
    amap_set(ar, slot + 1);
    ramin++;
}

/*
 * lay - turn the daughter block of the executing cell into an artifact
 *       (design section 8): the checks of divide; a record in the
 *       reaper queue, at the bottom, not in the slicer queue; the layer's
 *       copy counts reset, nothing else of it changes (ED13). The sham
 *       (lay with flag N) frees the block instead.
 */
void lay(void)
{   Pcells cp = ce, ar;
    int32_t gsz = cp->d.MovOffMax - cp->d.MovOffMin + 1, slot;
    int32_t thresh = (int32_t)(cp->md.s * MovPropThrDiv * PLOIDY);
    ECell *e;

    if (cp->md.s < MinCellSize || gsz < MinGenMemSiz || gsz < thresh ||
        cp->d.mov_daught < thresh || cp->d.ne.a != cp->q.htis.a ||
        cp->d.ne.i != cp->q.htis.i)
    {   cp->c.c->fl.E = 1;
        return;
    }
    ExpCount[EXP_LAY]++;
    if (EcoArtifacts)
    {   ar = artrecord();
        slot = (int32_t)slotof(ar);
        ar->ld = 1;
        ar->mm = cp->md;
        ar->d.genome = soup + ar->mm.p;
        e = EcoCellNew(ar->q.htis.a, ar->q.htis.i);
        memset(e, 0, sizeof *e);
        e->kind = ECO_ARTIFACT;
        e->serial = ++artserial;
        e->laid = e->lastuse = ExpWork;
        e->lsize = cp->d.gen.size;
        memcpy(e->llabel, cp->d.gen.label, sizeof e->llabel);
        e->llabel[3] = 0;
        e->hash = codehash(ar->mm);
        e->lslot = slotof(cp);
        e->lid = EcoOf(cp) ? EcoOf(cp)->id : 0;
        amap_set(ar, slot + 1);
        artnum++;
        /* the bottom of the reaper queue: the layer's entry is in it, so
         * EntBotReaper's case of the first cell never applies */
        ar->q.p_reap = BottomReap->q.htis;
        ar->q.n_reap = BottomDummy->q.htis;
        BottomReap->q.n_reap = ar->q.htis;
        BottomDummy->q.p_reap = ar->q.htis;
        BottomReap = ar;
        if (RamSize)    /* A7: into RAM */
            ramplace(ar, slot);
        if (ObsEcoWanted())
            ObsEco(OBS_ECO_LAID, e->serial, (uint32_t)slot,
                (uint32_t)ar->mm.p, (uint32_t)ar->mm.s, slotof(cp));
    }
    else    /* the sham: the block is freed */
    {   MemDealloc(cp->md.p, cp->md.s);
        InitDeadMem(cp->md.p, cp->md.s, DeadMemInit);
    }
    cp->md.s = cp->md.p = 0;
    HostMapSync(cp);    /* hostmap.c: the block is no longer the layer's */
    cp->d.mov_daught = cp->d.MovOffMin = cp->d.MovOffMax = 0;
    cp->c.c->fl.E = 0;
}

void laysham(void)
{   lay();
}

/* the living layer of artifact e, or nullptr: the cell in its slot, if
 * it is the one that laid it (ED29) */
static Pcells layer(const ECell *e)
{   Pcells lp;
    ECell *l;

    if (!e->lid || e->lslot >= (uint32_t)(NumCelAr * CelArSiz))
        return nullptr;
    lp = slotcell(e->lslot);
    return lp->ld && (l = EcoOf(lp)) && l->kind == ECO_CELL &&
        l->id == e->lid ? lp : nullptr;
}

/* the layer's slot plus 1 while it lives, else 0 (the observer) */
uint32_t EcoLayerSlot(const ECell *e)
{   return layer(e) ? e->lslot + 1 : 0;
}

/*
 * EcoRoyalty - out: tasks got by cell cp for an out executed in an
 *              artifact are credited to its living layer too (ED29),
 *              into its own tasks and its colony's union
 */
void EcoRoyalty(Pcells cp, uint32_t got)
{   int32_t k;
    ECell *e;
    Pcells lp;
    WCell *w;

    if (!amap || !(k = amap[ad(is.oip)]))
        return;
    e = EcoOf(slotcell((uint32_t)k - 1));
    if (!e || !(lp = layer(e)) || lp == cp)
        return;
    if ((w = WorldCell(lp->q.htis.a, lp->q.htis.i)) && w->used)
    {   uint32_t fresh = got & ~(uint32_t)w->done;

        w->done |= (uint16_t)got;
        WorldPoolTake(w, fresh);    /* task pools: the layer takes too */
    }
    EcoCredit(lp, got);
    for (; got; got &= got - 1)
        e->royalties++;
}

/*
 * EcoAgoraRecord - agora.c: the record of an agora entry with code at m:
 *                  an artifact record marked as the agora's, in amap, in
 *                  neither the slicer nor the reaper queue, with no layer
 *                  (docs/agora-sketch.md, section 4)
 */
Pcells EcoAgoraRecord(Mem m, uint32_t aid, uint32_t origin)
{   Pcells ar = artrecord();
    ECell *e;

    ar->ld = 1;
    ar->mm = m;
    ar->d.genome = soup + m.p;
    ar->q.p_reap = ar->q.n_reap = ar->q.htis;   /* outside the queue */
    e = EcoCellNew(ar->q.htis.a, ar->q.htis.i);
    memset(e, 0, sizeof *e);
    e->kind = ECO_ARTIFACT;
    e->agora = 1;
    e->origin = (uint8_t)origin;
    e->aid = aid;
    e->hash = codehash(m);
    amap_set(ar, (int32_t)slotof(ar) + 1);
    agnum++;
    return ar;
}

/*
 * EcoAgoraFree - agora.c: the record of an agora entry that left; its
 *                slots are agora.c's
 */
void EcoAgoraFree(Pcells ar)
{   ECell *e = EcoOf(ar);

    amap_set(ar, 0);
    if (e)
        memset(e, 0, sizeof *e);
    agnum--;
    EcoQuiet = true;
    InitCell((int32_t)ar->q.htis.a, (int32_t)ar->q.htis.i, ar);
    EcoQuiet = false;
}

static int byserial(const void *a, const void *b)
{   uint32_t x = ((const uint32_t *)a)[0], y = ((const uint32_t *)b)[0];

    return x < y ? -1 : x > y;
}

/*
 * EcoPromote - at the barrier, the agora (docs/agora-sketch.md, 8):
 *              every own artifact used AgoraPromote times or more and
 *              not yet promoted is published with PUB, in order of
 *              laying, until PUB says the epoch's slot is full; each one
 *              published (or one that can never fit) is marked promoted
 */
void EcoPromote(int (*pub)(const Instruction *c, int32_t n, uint32_t h))
{   uint32_t (*l)[2] = nullptr;
    size_t n = 0, cap = 0, k;
    int32_t i, j;
    ECell *e;

    for (i = 0; i < NumCelAr; i++)
        for (j = 0; j < CelArSiz; j++)
            if (cells[i][j].ld && (e = EcoCell((uint32_t)i, (uint32_t)j))
                && e->kind == ECO_ARTIFACT && !e->agora && !e->promoted &&
                e->uses >= (uint32_t)AgoraPromote)
            {   if (n == cap)
                {   cap = cap ? 2 * cap : 64;
                    l = (uint32_t (*)[2]) realloc(l, cap * sizeof *l);
                    if (!l)
                        efail("out of memory for the promotions");
                }
                l[n][0] = e->serial;
                l[n++][1] = (uint32_t)(i * CelArSiz + j);
            }
    if (n)
        qsort(l, n, sizeof *l, byserial);
    for (k = 0; k < n; k++)
    {   Pcells ar = slotcell(l[k][1]);
        int r = pub(soup + ar->mm.p, ar->mm.s, codehash(ar->mm));

        if (!r)
            break;
        EcoOf(ar)->promoted = 1;
    }
    free(l);
}

/*
 * EcoReapArtifact - ReapCell of an artifact record (the reaper took its
 *                   entry): its memory is freed as a cell's, the code
 *                   stays as dead code (DeadMemInit 0); no genebank
 *                   bookkeeping, no DeathNum. Returns false for a cell.
 */
bool EcoReapArtifact(Pcells cr)
{   ECell *e;
    uint32_t slot;

    if (!EcoArtifacts || !(e = EcoOf(cr)) || e->kind != ECO_ARTIFACT)
        return false;
    slot = slotof(cr);
    ExpCount[EXP_ARTREAP]++;
    if (ObsEcoWanted())
        ObsEco(OBS_ECO_REAPED, e->serial, slot, (uint32_t)cr->mm.p,
            e->uses, (uint32_t)((ExpWork - e->laid) / 1000000u));
    if (!EcoRamIn(cr->mm.p))    /* RAM is not the allocator's (A7) */
        MemDealloc(cr->mm.p, cr->mm.s);
    InitDeadMem(cr->mm.p, cr->mm.s, DeadMemInit);
    amap_set(cr, 0);
    RmvFrmReaper(cr);
    memset(e, 0, sizeof *e);
    artnum--;
    EcoQuiet = true;
    InitCell((int32_t)cr->q.htis.a, (int32_t)cr->q.htis.i, cr);
    EcoQuiet = false;
    return true;
}

/* AD14: true the first time the active cell uses the artifact e in this
 * epoch (set s), false after that */
static bool firstuse(UseSet *s, const ECell *e)
{   const ECell *u = EcoOf(ce);
    uint64_t key = (uint64_t)(e->agora ? e->aid | 0x80000000u : e->serial)
        << 32 | (u ? u->id : 0);
    uint32_t h, k;

    if (2 * (s->num + 1) > s->cap)     /* grow: at most half full */
    {   uint32_t ncap = s->cap ? 2 * s->cap : 4096;
        uint64_t *n = (uint64_t *) calloc(ncap, sizeof *n), *o = s->set;

        if (!n)
            efail("out of memory for a use set (ArtUseOnce, tournament)");
        for (k = 0; k < s->cap; k++)
            if (o[k])
            {   for (h = (uint32_t)(o[k] * 0x9e3779b97f4a7c15u >> 40) &
                    (ncap - 1); n[h]; h = (h + 1) & (ncap - 1))
                    ;
                n[h] = o[k];
            }
        free(o);
        s->set = n;
        s->cap = ncap;
    }
    for (h = (uint32_t)(key * 0x9e3779b97f4a7c15u >> 40) & (s->cap - 1);
        s->set[h]; h = (h + 1) & (s->cap - 1))
        if (s->set[h] == key)
            return false;
    s->set[h] = key;
    s->num++;
    return true;
}

static void useclear(UseSet *s)
{   if (s->num)
    {   memset(s->set, 0, s->cap * sizeof *s->set);
        s->num = 0;
    }
}

/* EcoEpoch - the barrier of a multi-soup run (multisoup.c): AD14 and the
 * tournament count every use again */
void EcoEpoch(void)
{   useclear(&onceset);
    useclear(&tnset);
}

/* a use of artifact ar (ED13): ArtUseDown places (AD13; 1) down the
 * reaper queue, its last use now; its living layer's entry one place down
 * too (ED29). With ArtUseOnce (AD14) only the first use by a cell in an
 * epoch is a use. how: 0 entered (EcoUse), 1 taken (take), 2 tried (try),
 * for the agora's event. runon: the CPU ran on into it from the artifact
 * just before, no use for AD14 and the tournament */
static void artuse(Pcells ar, uint32_t how, bool runon)
{   ECell *e = EcoOf(ar);
    Pcells lp;
    int32_t k;

    if (ArtUseOnce && !firstuse(&onceset, e))
        return;
    if (e->agora)       /* not in the reaper queue (agora.c) */
    {   if (!runon && MsTourneyOn() && firstuse(&tnset, e))
            MsTourneyUse(e->origin);    /* the tournament's count (A6) */
        AgoraUsed(e->aid);
        if (ObsEcoWanted())     /* the user: the active cell */
            ObsEco(OBS_ECO_AGORAUSE, e->aid, e->origin,
                (uint32_t)ce->d.gen.size,
                (uint32_t)(uint8_t)ce->d.gen.label[0] |
                (uint32_t)(uint8_t)ce->d.gen.label[1] << 8 |
                (uint32_t)(uint8_t)ce->d.gen.label[2] << 16 | how << 24,
                slotof(ce));
        return;
    }
    for (k = 0; k < ArtUseDown; k++)
        DownReaper(ar);
    e->lastuse = ExpWork;
    e->uses++;
    ExpCount[EXP_ARTUSE]++;
    if ((lp = layer(e)))    /* the shield (ED29) */
    {   DownReaper(EcoEntry(lp));
        e->shields++;
    }
}

/*
 * EcoUse - after an instruction (SystemWork): a CPU that entered an
 *          artifact, from ip at oip, uses it (ED13): one place down the
 *          reaper queue, its last use now; its living layer's entry one
 *          place down too (ED29). Only when the CPU that ran the
 *          instruction is still the active one (join may change it).
 */
void EcoUse(int32_t ip, int32_t oip)
{   int32_t k;
    bool runon;

    if (!amap || ce->c.ac != is.oac || !(k = amap[ad(ip)]) ||
        amap[ad(oip)] == k)
        return;
    runon = amap[ad(oip)] && ad(oip + 1) == ad(ip);
    if (ArtUseOnce && runon)
        return;     /* AD14: ran on from one artifact into the next */
    artuse(slotcell((uint32_t)k - 1), 0, runon);
}

/* ---- take (step E5, design section 10) ---- */

enum { TAKE_CELL, TAKE_ART, TAKE_DEAD };

/* the complement of the template of size s at o starts at a */
static bool tmatches(int32_t o, int32_t a, int32_t s)
{   int32_t k;

    for (k = 0; k < s; k++)
        if (soup[ad(o + k)] + soup[ad(a + k)] != NopS)
            return false;
    return true;
}

/* address a lies in region m */
static bool inmem(Mem m, int32_t a)
{   return m.s > 0 && ad(a - m.p) < m.s;
}

/*
 * search - take: the nearest complement of the template of size s after
 *          the instruction, outward from it as ctemplate does for adro
 *          (forward first at the same distance, flaw() on the address
 *          found), skipping candidates that start in the cell's own
 *          memory or daughter (ED14); its first address, or -1
 */
static int32_t search(int32_t s, bool own)
{   int32_t o = ad(ce->c.c->ip + 1), f = ad(o + s), b = ad(ce->c.c->ip - 1);
    int32_t l, a;

    if (s < MinTemplSize || s > SoupSize)
        return -1;
    for (l = 1; l <= Search_limit; l++)
    {   a = -1;
        if (tmatches(o, f, s) && (own || (!inmem(ce->mm, f) &&
            !inmem(ce->md, f))))
            a = f;
        else if (tmatches(o, b, s) && (own || (!inmem(ce->mm, b) &&
            !inmem(ce->md, b))))
            a = b;
        if (a >= 0)
        {   a += flaw();    /* once: ad() evaluates its argument more
                             * than once */
            return ad(a);
        }
        f = ad(f + 1);
        b = ad(b - 1);
    }
    if ((a = EcoRamFind(o, s)) >= 0 ||     /* RAM (AD22) */
        (AgoraOn && (a = AgoraFind(o, s)) >= 0))    /* agora.c (AD5) */
    {   a += flaw();
        return ad(a);
    }
    return -1;
}

/* write instruction v at d for take, with the bookkeeping of MovCopy;
 * a copy into the own daughter extends MovOffMin and MovOffMax, once
 * movii has written into her, but not mov_daught, the count of the 70 %
 * rule (ED9) */
static void takewrite(int32_t d, int32_t sv, Instruction v, Pcells **clist,
    int32_t *nclist)
{   Instruction old = soup[d];
    int32_t off;

    soup[d] = v;
    if (RateMovMut && ++CountMovMut >= RateMovMut)
    {   mut_site(soup + d, 0);
        CountMovMut = tlrand() % RateMovMut;
        TotMovMut++;
        ce->d.nonslfmut = 1;
    }
    ThrdAnaDatCollMov(sv - ce->mm.p, sv, d);
    if (GeneBnker && WatchMov)
        GenExMov(d, sv, sv - ce->mm.p, d - ce->mm.p);
    AllocSoupUpdEvent(&(ce->cell_thrdanadat), sv, d);
    if (inmem(ce->md, d))
    {   /* until movii writes into this daughter, MovOffMin and MovOffMax
         * may hold the last daughter's extent, which the genetic
         * operators of divide would trust: left alone then */
        off = ad(d - ce->md.p);
        if (ce->d.mov_daught && off < ce->d.MovOffMin)
            ce->d.MovOffMin = off;
        if (ce->d.mov_daught && off > ce->d.MovOffMax)
            ce->d.MovOffMax = off;
    }
    else if (GeneBnker && soup[d] != old)
        MutBookeep(d, 1, clist, nclist);
}

/*
 * dotake - take and its sham (ED4, ED9, ED14): copies min(cx, TakeMax)
 *          instructions after the nearest complement of the template
 *          outside the own cell to [ax], slot by slot under the write
 *          rule of movii, stopping at the first refused slot; ax += n,
 *          cx = n, cost 1 + n, error if n = 0. The sham does all of it
 *          but the writes (Q5).
 */
static void dotake(bool sham)
{   Cpu *c = ce->c.c;
    int32_t t, src, dst, n0, n = 0, k, cls, ht;
    uint32_t h = 2166136261u, k1;
    Pcells *clist = nullptr;
    int32_t nclist = 0;

    c->fl.E = c->fl.S = c->fl.Z = 0;
    if ((t = search(is.sval2, false)) < 0)
    {   c->fl.E = 1;
        return;
    }
    src = ad(t + is.sval2);
    if (amap && (k1 = (uint32_t)amap[t]))
        cls = TAKE_ART;
    else
    {   (void)HostMapFind(t, &ht);
        cls = ht ? TAKE_CELL : TAKE_DEAD;
    }
    n0 = *(is.dreg2) > 0 ? (int32_t)(*(is.dreg2) < TakeMax ? *(is.dreg2) :
        TakeMax) : 0;
    dst = ad((int32_t)*(is.dreg));
    for (k = 0; k < n0; k++)
    {   int32_t d = ad(dst + k), sv = ad(src + k);

        if (d == sv || !PrivWrite(ce, d))
            break;
        h = (h ^ (uint8_t)soup[sv]) * 16777619u;
        if (!sham)
            takewrite(d, sv, soup[sv], &clist, &nclist);
        n++;
    }
    if (!sham)
        CellMutBookeep(clist, nclist);
    ExpCount[EXP_TAKE]++;
    ExpCount[EXP_TAKEN] += (uint64_t)n;
    ExpCount[cls == TAKE_CELL ? EXP_TAKECELL : cls == TAKE_ART ?
        EXP_TAKEART : EXP_TAKEDEAD]++;
    if (cls == TAKE_ART)
        artuse(slotcell(k1 - 1), 1, false);
    if (ObsEcoWanted())
        ObsEco(OBS_ECO_TRANSFER, (uint32_t)src, (uint32_t)dst,
            (uint32_t)n | (uint32_t)cls << 8 | (uint32_t)sham << 15, h,
            slotof(ce));
    *(is.dreg) = (Reg)ad((int32_t)*(is.dreg) + n);
    *(is.dreg2) = (Reg)n;
    is.dib = (uint8_t)(1 + n);
    if (!n)
        c->fl.E = 1;
}

void take(void)
{   dotake(false);
}

void takesham(void)
{   dotake(true);
}

/* ---- try (step E6, design section 11) ---- */

/* the instructions a trial executes, by execute function (bound by
 * mnemonic from idt[], soup_in.h: the math group is add there); inp and
 * out are replaced by their sandbox versions (ED15) */
static bool allowed(void (*ex)(void))
{   return ex == nop || ex == not0 || ex == shl || ex == shr ||
        ex == movdd || ex == skip || ex == add ||
        ex == nand || ex == push || ex == pop || ex == adr || ex == tcall;
}

/*
 * sandbox - run the code at entry on the current CPU for at most TryMax
 *           steps, or until a ret at call depth 0 (not executed, not a
 *           step); returns the mask of the tasks offered with out, and
 *           the steps in *steps. The caller restores the CPU and is.
 *           Nothing here draws (RateFlaw 0), watches templates (WatchTem
 *           0), writes the soup or touches the cell's world record.
 */
static uint32_t sandbox(int32_t entry, int32_t *steps)
{   Cpu *c = ce->c.c;
    WCell tw = *WorldCell(ce->q.htis.a, ce->q.htis.i);
    void (*ex)(void);
    uint32_t mask = 0;
    int32_t n = 0, depth = 0, di;

    c->ip = entry;
    while (n < TryMax)
    {   di = soup[c->ip];
        if (di < 0 || di >= InstNum)    /* as FetchDecode */
        {   di %= InstNum;
            if (di < 0)
                di = -di;
        }
        ce->c.d = id + di;
        is.eins = &soup[c->ip];
        is.oip = c->ip;
        is.pdi = is.di;
        is.di = di;
        is.dmod = is.dran = 0;
        (*id[di].decode)();
        if (ce->c.d->mnid == MN_ret && !depth)
            break;
        n++;
        ex = id[di].execute;
        if (ex == inp)  /* a private input pointer */
        {   *(is.dreg) = (Reg)tw.in[tw.next];
            tw.next = (uint8_t)((tw.next + 1) % 3);
            DoFlags();
        }
        else if (ex == out || ex == outsham)    /* no budget, no credit */
            mask |= WorldMatch(&tw, (uint32_t)*(is.dreg));
        else if (allowed(ex))
        {   (*ex)();
            if (ce->c.d->mnid == MN_ret)
                depth--;
            else if (ex == tcall && !c->fl.E)
                depth++;
        }
        else
            c->fl.E = 1;    /* blocked: no effect */
        c->ip = ad(c->ip + is.iip);
    }
    *steps = n;
    return mask;
}

/*
 * dotry - try and its sham (ED10, ED15): find the nearest complement of
 *         the template, own genome included, run the code after it in
 *         the sandbox; afterwards the CPU and the decode state are as
 *         before but cx = the mask (0 in the sham), flags clear; cost
 *         1 + steps. No template or no complement: error flag, cost 1
 */
static void dotry(bool sham)
{   Cpu *c = ce->c.c, save;
    PInst isave;
    InstDef *dsave = ce->c.d;
    int32_t t, entry, steps, rf = RateFlaw, wt = WatchTem;
    int32_t bb = BitBucket;
    uint32_t mask, k1;

    if (!is.sval2 || (t = search(is.sval2, true)) < 0)
    {   c->fl.E = 1;
        return;
    }
    entry = ad(t + is.sval2);
    if (amap && (k1 = (uint32_t)amap[entry]))
        artuse(slotcell(k1 - 1), 2, false);   /* a use (section 9) */
    save = *c;
    isave = is;
    RateFlaw = WatchTem = 0;
    mask = sandbox(entry, &steps);
    RateFlaw = rf;
    WatchTem = wt;
    BitBucket = bb;
    *c = save;
    is = isave;
    ce->c.d = dsave;
    *(is.dreg) = sham ? 0 : (Reg)mask;
    c->fl.E = c->fl.S = c->fl.Z = 0;
    is.dib = (uint8_t)(1 + steps);
    ExpCount[EXP_TRY]++;
    ExpCount[EXP_TRYSTEP] += (uint64_t)steps;
    if (mask)
        ExpCount[EXP_TRYHIT]++;
    if (ObsEcoWanted())
        ObsEco(OBS_ECO_TRIAL, slotof(ce), (uint32_t)entry, (uint32_t)steps,
            mask | (uint32_t)sham << 15, (uint32_t)ce->mm.p);
}

void tryins(void)
{   dotry(false);
}

void trysham(void)
{   dotry(true);
}

/* the size of the template after the instruction */
static int32_t tsize(void)
{   int32_t a = ad(ce->c.c->ip + 1), s = 0;

    while (soup[ad(a + s)] == Nop0 || soup[ad(a + s)] == Nop1)
        s++;
    return s;
}

/* decode take: the template, and with one the registers of the map's
 * field (ax the destination, cx the count) read with flaw() as decadr
 * does (design section 10) */
void ptake(void)
{   int32_t s = tsize(), r0, r1;

    is.sval2 = s;
    is.iip = s + 1;
    if (s)
    {   /* one flaw() each, before mo(), which evaluates its argument
         * more than once */
        r0 = tadd32(flaw(), ce->c.d->re[0]);
        r1 = tadd32(flaw(), ce->c.d->re[1]);
        is.dreg = &(ce->c.c->re[mo(r0, NUMREG)]);
        is.dreg2 = &(ce->c.c->re[mo(r1, NUMREG)]);
    }
    else
        is.dreg = is.dreg2 = &BitBucket;
}

/* decode try: the template after it (size in sval2, skipped) and the
 * register of the map field (cx) for the mask, read with flaw() as
 * decadr does, drawn before mo() as in ptake */
void ptry(void)
{   int32_t s = tsize(), r0;

    is.sval2 = s;
    is.iip = s + 1;
    if (s)
    {   r0 = tadd32(flaw(), ce->c.d->re[0]);
        is.dreg = &(ce->c.c->re[mo(r0, NUMREG)]);
    }
    else
        is.dreg = &BitBucket;
}

/* ---- soup-file variables (GetAVar, WriteSoup) ---- */

/*
 * EcoVar - a ColonyMax, TakeMax, TryMax, ArtDiscount, ArtUseDown,
 *          ArtUseOnce or MaxCellSize line of a soup file, or a monitor request for one; returns 1
 *          if the name is one of them
 */
int32_t EcoVar(const int8_t *data, int32_t alterflag, int32_t MonReq)
{   const char *d = (const char *)data;

#define EVAR(NAME, VAR) \
    if (!strncmp(d, NAME, sizeof(NAME) - 1)) \
    {   if (MonReq) \
        {   tstrcpy((char *)vqu.name, NAME, TARRAYSIZE(vqu.name)); \
            tsnprintf((char *)vqu.value, TARRAYSIZE(vqu.value), "%d", \
                (int)(VAR)); \
        } \
        else if (alterflag) \
            sscanf(d, NAME " = %d", &(VAR)); \
        vqu.type = 'i'; \
        vqu.i = (VAR); \
        return 1; \
    }

    EVAR("ColonyMax", ColonyMax)
    EVAR("TakeMax", TakeMax)
    EVAR("TryMax", TryMax)
    EVAR("ArtDiscount", ArtDiscount)
    EVAR("ArtUseDown", ArtUseDown)
    EVAR("ArtUseOnce", ArtUseOnce)
    EVAR("MaxCellSize", MaxCellSize)
    EVAR("RamSize", RamSize)
    EVAR("RamDiscount", RamDiscount)
#undef EVAR
    return 0;
}

/* EcoWriteVars - the E variables, in soup_out (only with EcoOn) */
void EcoWriteVars(FILE *ouf)
{   if (!EcoOn)
        return;
    tfprintf(ouf, "ColonyMax = %d\n", ColonyMax);
    tfprintf(ouf, "TakeMax = %d\n", TakeMax);
    tfprintf(ouf, "TryMax = %d\n", TryMax);
    if (ArtDiscount > 1)  /* ED38: only when on */
        tfprintf(ouf, "ArtDiscount = %d\n", ArtDiscount);
    if (MaxCellSize > 0)  /* ED39: only when on */
        tfprintf(ouf, "MaxCellSize = %d\n", MaxCellSize);
    if (ArtUseDown != 1)  /* AD13 */
        tfprintf(ouf, "ArtUseDown = %d\n", ArtUseDown);
    if (ArtUseOnce)       /* AD14 */
        tfprintf(ouf, "ArtUseOnce = %d\n", ArtUseOnce);
    if (RamSize)          /* A7 */
    {   tfprintf(ouf, "RamSize = %d\n", RamSize);
        tfprintf(ouf, "RamDiscount = %d\n", RamDiscount);
    }
}

/* EcoRamWrite - A7's section of the checkpoint, after the ecology's:
 * "RAMC", then ramin, ramout, ramskip, ramexe */
void EcoRamWrite(void (*u64)(uint64_t), void (*bytes)(const void *, size_t))
{   bytes("RAMC", 4);
    u64(ramin); u64(ramout); u64(ramskip); u64(ramexe);
}

void EcoRamRead(uint64_t (*u64)(void))
{   ramin = u64(); ramout = u64(); ramskip = u64(); ramexe = u64();
}

/* ---- the checkpoint (checkpoint.c, design section 13) ---- */

/* the bytes of the ecology section after its tag and length */
static size_t secsize(void)
{   size_t n = 12;
    int32_t i, j;
    ECell *e;

    for (i = 0; i < NumCelAr; i++)
        for (j = 0; j < CelArSiz; j++)
            if (cells[i][j].ld && (e = EcoCell((uint32_t)i, (uint32_t)j))
                && e->kind && !e->agora)
            {   n += 9;
                if (e->kind == ECO_CELL)
                {   n += 4;
                    if (e->colony == (uint32_t)i * CelArSiz + j + 1)
                        n += 7 + 4u * e->nmem;
                }
                else
                    n += 36;
                n += e->kind == ECO_CELL ? 4 : 16;     /* the tail */
            }
    return n + 4;
}

/*
 * EcoCheckpointWrite - "ECOL", u32 length of the rest, the two serial
 *                      counters, u32 n, then n records (design 13); then
 *                      the tail of step E4b (ED29): u32 the last cell
 *                      identity, and per record in the same order, a
 *                      cell's identity, or an artifact's layer slot,
 *                      layer identity, royalties and shields
 */
void EcoCheckpointWrite(void (*u8)(uint8_t), void (*u16)(uint16_t),
    void (*u32)(uint32_t), void (*u64)(uint64_t),
    void (*bytes)(const void *, size_t))
{   int32_t i, j, k;
    uint32_t n = 0;
    ECell *e;

    for (i = 0; i < NumCelAr; i++)
        for (j = 0; j < CelArSiz; j++)
            if (cells[i][j].ld && (e = EcoCell((uint32_t)i, (uint32_t)j))
                && e->kind && !e->agora)
                n++;
    bytes("ECOL", 4);
    u32((uint32_t)secsize());
    u32(colserial);
    u32(artserial);
    u32(n);
    for (i = 0; i < NumCelAr; i++)
        for (j = 0; j < CelArSiz; j++)
            if (cells[i][j].ld && (e = EcoCell((uint32_t)i, (uint32_t)j))
                && e->kind && !e->agora)
            {   u32((uint32_t)i);
                u32((uint32_t)j);
                u8(e->kind);
                if (e->kind == ECO_CELL)
                {   u32(e->colony);
                    if (e->colony == (uint32_t)i * CelArSiz + j + 1)
                    {   u8(e->nmem);
                        u16(e->uni);
                        u32(e->serial);
                        for (k = 0; k < e->nmem; k++)
                            u32(e->mem[k]);
                    }
                }
                else
                {   u32(e->serial);
                    u32(e->uses);
                    u64(e->laid);
                    u64(e->lastuse);
                    u32((uint32_t)e->lsize);
                    bytes(e->llabel, 4);
                    u32(e->hash);
                }
            }
    u32(cellserial);
    for (i = 0; i < NumCelAr; i++)
        for (j = 0; j < CelArSiz; j++)
            if (cells[i][j].ld && (e = EcoCell((uint32_t)i, (uint32_t)j))
                && e->kind && !e->agora)
            {   if (e->kind == ECO_CELL)
                    u32(e->id);
                else
                {   u32(e->lslot);
                    u32(e->lid);
                    u32(e->royalties);
                    u32(e->shields);
                }
            }
}

/*
 * EcoCheckpointRead - the ecology section, after its tag; refuses
 *                     records that do not fit the cells read before
 */
void EcoCheckpointRead(uint8_t (*u8)(void), uint16_t (*u16)(void),
    uint32_t (*u32)(void), uint64_t (*u64)(void),
    void (*bytes)(void *, size_t), void (*fail)(const char *))
{   uint32_t n, a, i, k, len, r, got = 12, *order;
    ECell *e;

    EcoReset();
    len = u32();
    colserial = u32();
    artserial = u32();
    n = u32();
    order = (uint32_t *) calloc(n ? n : 1, sizeof *order);
    if (!order)
        fail("out of memory for the ecology section");
    for (r = 0; r < n; r++)
    {   a = u32();
        i = u32();
        if (a >= (uint32_t)NumCelAr || i >= (uint32_t)CelArSiz ||
            !cells[a][i].ld)
            fail("ecology state for a slot without a live record");
        order[r] = a * (uint32_t)CelArSiz + i;
        e = EcoCellNew(a, i);
        memset(e, 0, sizeof *e);
        e->kind = u8();
        got += 9;
        if (e->kind == ECO_CELL)
        {   e->colony = u32();
            got += 4;
            if (e->colony == a * (uint32_t)CelArSiz + i + 1)
            {   e->nmem = u8();
                got += 7 + 4u * e->nmem;
                if (!e->nmem || e->nmem > ECO_MEMBERS)
                    fail("colony size out of range");
                e->uni = u16();
                e->serial = u32();
                for (k = 0; k < e->nmem; k++)
                    e->mem[k] = u32();
            }
        }
        else if (e->kind == ECO_ARTIFACT)
        {   e->serial = u32();
            e->uses = u32();
            e->laid = u64();
            e->lastuse = u64();
            e->lsize = (int32_t)u32();
            bytes(e->llabel, 4);
            e->hash = u32();
            got += 36;
            if (!EcoArtifacts || !cells[a][i].mm.s)
                fail("an artifact without lay in the map, or without code");
            amap_set(&cells[a][i], (int32_t)(a * (uint32_t)CelArSiz + i) + 1);
            artnum++;
        }
        else
            fail("unknown kind of ecology record");
    }
    /* the tail of step E4b; a section written before it has none: its
     * cells have no identity, so its artifacts have no layer */
    if (len > got)
    {   cellserial = u32();
        got += 4;
        for (r = 0; r < n; r++)
        {   e = EcoCell(order[r] / (uint32_t)CelArSiz,
                order[r] % (uint32_t)CelArSiz);
            if (e->kind == ECO_CELL)
            {   e->id = u32();
                got += 4;
                if (e->id > cellserial)
                    fail("a cell identity not given yet");
            }
            else
            {   e->lslot = u32();
                e->lid = u32();
                e->royalties = u32();
                e->shields = u32();
                got += 16;
                if (e->lid > cellserial)
                    fail("an artifact's layer identity not given yet");
            }
        }
    }
    else
        cellserial = 0;
    free(order);
    if (len != got)
        fail("unexpected size of the ecology section");
    members = 0;
    /* every member must belong to a live founder that lists it */
    for (a = 0; a < (uint32_t)NumCelAr; a++)
        for (i = 0; i < (uint32_t)CelArSiz; i++)
        {   ECell *f;
            uint32_t s = a * (uint32_t)CelArSiz + i;

            if (!cells[a][i].ld || !(e = EcoCell(a, i)) ||
                e->kind != ECO_CELL || !e->colony)
                continue;
            f = EcoCell((e->colony - 1) / (uint32_t)CelArSiz,
                (e->colony - 1) % (uint32_t)CelArSiz);
            if (!f || f->kind != ECO_CELL || f->colony != e->colony)
                fail("a colony member without its founder");
            for (k = 0; k < f->nmem && f->mem[k] != s; k++)
                ;
            if (k == f->nmem)
                fail("a colony member its founder does not list");
            if (f != e)
                members++;
        }
}

/*
 * EcoCheckpointCheck - after the queues are restored: every member a
 *                      founder lists is live and in its colony, members
 *                      are outside the reaper queue, and the queue holds
 *                      EcoReapLen entries, none of them a member
 */
void EcoCheckpointCheck(void (*fail)(const char *))
{   int32_t i, j, k, n = 0, na = 0, nm = 0;
    ECell *e, *m;
    Pcells cp;

    if (!EcoOn)
        return;
    for (i = 0; i < NumCelAr; i++)
        for (j = 0; j < CelArSiz; j++)
        {   cp = &cells[i][j];
            if (cp->ld && (e = EcoCell((uint32_t)i, (uint32_t)j)) &&
                e->kind == ECO_ARTIFACT && e->agora)
                continue;       /* the agora's (agora.c) */
            if (cp->ld && (e = EcoCell((uint32_t)i, (uint32_t)j)) &&
                e->kind == ECO_ARTIFACT)
            {   na++;
                if (cp->md.s || !cp->mm.s)
                    fail("an artifact with a daughter block or no code");
                for (k = 0; k < cp->mm.s; k++)
                    if (!amap || amap[ad(cp->mm.p + k)] != slotof(cp) + 1)
                        fail("an artifact's memory not in the map");
                continue;
            }
            if (!cp->ld || !(e = EcoCell((uint32_t)i, (uint32_t)j)) ||
                e->kind != ECO_CELL || !e->colony)
                continue;
            if (e->colony == slotof(cp) + 1)
            {   if (e->mem[0] != slotof(cp))
                    fail("a founder that is not the first member");
                for (k = 1; k < e->nmem; k++)
                {   Pcells mc = slotcell(e->mem[k]);

                    m = EcoOf(mc);
                    if (!mc->ld || !m || m->colony != e->colony)
                        fail("a founder lists a cell outside its colony");
                }
            }
            else if (cp->q.n_reap.a != cp->q.htis.a ||
                cp->q.n_reap.i != cp->q.htis.i ||
                cp->q.p_reap.a != cp->q.htis.a ||
                cp->q.p_reap.i != cp->q.htis.i)
                fail("a colony member in the reaper queue");
        }
    if (amap)
        for (k = 0; k < SoupSize; k++)
            nm += amap[k] != 0 && !AgoraIn(k);
    if (na != artnum || (!na && nm))
        fail("the artifact count or map does not match the records");
    if (!NumCells)
        return;
    for (cp = TopReap; ; cp = &cells[cp->q.n_reap.a][cp->q.n_reap.i])
    {   if (cp->q.htis.a == 0 && cp->q.htis.i < 2)
            break;
        if (EcoMember(cp) || ++n > EcoReapLen())
            fail("the reaper queue does not hold the colonies' entries");
        if (cp == BottomReap)
            break;
    }
    if (n != EcoReapLen())
        fail("the reaper queue does not hold the colonies' entries");
}
