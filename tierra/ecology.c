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
 * checkpoint section. divc, lay, take and try fail with the error flag
 * until their own steps (E3-E6).
 *
 * Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
 * all of it, under the terms of the Tierra license in tierra/license.h.
 */

#include "license.h"
#include "tierra.h"
#include "globals.h"

bool EcoOn;                 /* the map names divc, lay, take or try */
bool EcoColonies;           /* the map names divc without flag N */
bool EcoArtifacts;          /* the map names lay without flag N */
int32_t ColonyMax = 8;      /* members per colony, founder included */
int32_t TakeMax = 32;       /* instructions per take */
int32_t TryMax = 64;        /* steps per try */

static ECell *ec;           /* the side table */
static size_t ecn;          /* its length in records */
static uint32_t colserial;  /* serial numbers given to colonies */
static uint32_t artserial;  /* serial numbers given to artifacts */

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
{   if (ec)
        memset(ec, 0, ecn * sizeof(ECell));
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

/* the tasks of the cell's colony: the union, or the cell's own tasks */
uint16_t EcoTasks(Pcells cp)
{   WCell *w = WorldCell(cp->q.htis.a, cp->q.htis.i);
    ECell *f = EcoColonies ? EcoColonyOf(cp) : nullptr;

    if (f)
        return f->uni;
    return w && w->used ? w->done : 0;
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
            {   if (e->kind == ECO_ARTIFACT)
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

/* until their own steps, the E instructions fail (step E1) */
static void notyet(void)
{   ce->c.c->fl.E = 1;
}

void divc(void) { notyet(); }
void divcsham(void) { notyet(); }
void lay(void) { notyet(); }
void laysham(void) { notyet(); }
void take(void) { notyet(); }
void takesham(void) { notyet(); }
void tryins(void) { notyet(); }
void trysham(void) { notyet(); }

/*
 * ptake, ptry - decode take and try: the template after the instruction
 *               is skipped (step E1; the searches come in E5 and E6)
 */
static int32_t tsize(void)
{   int32_t a = ad(ce->c.c->ip + 1), s = 0;

    while (soup[ad(a + s)] == Nop0 || soup[ad(a + s)] == Nop1)
        s++;
    return s;
}

void ptake(void)
{   is.iip = tsize() + 1;
}

void ptry(void)
{   is.iip = tsize() + 1;
}

/* ---- soup-file variables (GetAVar, WriteSoup) ---- */

/*
 * EcoVar - a ColonyMax, TakeMax or TryMax line of a soup file, or a
 *          monitor request for one; returns 1 if the name is one of them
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
                && e->kind)
            {   n += 9;
                if (e->kind == ECO_CELL)
                {   n += 4;
                    if (e->colony == (uint32_t)i * CelArSiz + j + 1)
                        n += 7 + 4u * e->nmem;
                }
                else
                    n += 36;
            }
    return n;
}

/*
 * EcoCheckpointWrite - "ECOL", u32 length of the rest, the two serial
 *                      counters, u32 n, then n records (design 13)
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
                && e->kind)
                n++;
    bytes("ECOL", 4);
    u32((uint32_t)secsize());
    u32(colserial);
    u32(artserial);
    u32(n);
    for (i = 0; i < NumCelAr; i++)
        for (j = 0; j < CelArSiz; j++)
            if (cells[i][j].ld && (e = EcoCell((uint32_t)i, (uint32_t)j))
                && e->kind)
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
}

/*
 * EcoCheckpointRead - the ecology section, after its tag; refuses
 *                     records that do not fit the cells read before
 */
void EcoCheckpointRead(uint8_t (*u8)(void), uint16_t (*u16)(void),
    uint32_t (*u32)(void), uint64_t (*u64)(void),
    void (*bytes)(void *, size_t), void (*fail)(const char *))
{   uint32_t n, a, i, k, len;
    ECell *e;

    EcoReset();
    len = u32();
    colserial = u32();
    artserial = u32();
    n = u32();
    for (; n; n--)
    {   a = u32();
        i = u32();
        if (a >= (uint32_t)NumCelAr || i >= (uint32_t)CelArSiz ||
            !cells[a][i].ld)
            fail("ecology state for a slot without a live record");
        e = EcoCellNew(a, i);
        memset(e, 0, sizeof *e);
        e->kind = u8();
        if (e->kind == ECO_CELL)
        {   e->colony = u32();
            if (e->colony == a * (uint32_t)CelArSiz + i + 1)
            {   e->nmem = u8();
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
        }
        else
            fail("unknown kind of ecology record");
    }
    (void)len;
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
        }
}
