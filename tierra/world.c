/*
 * world.c - world W: tasks, inputs and the reward in CPU time
 *
 * docs/world-sketch.md is the design; docs/world-plan.md the plan.
 * World W is on when the opcode map names inp or out (WorldInit, called
 * by ExpInit). Every cell that comes to life (GetFreeCell: inoculation,
 * immigration, division) gets three inputs from the experiment stream
 * (X4). inp reads them in turn; out offers a value, which is checked
 * against nine logic functions of the inputs (section 6). A task done
 * counts for the cell's whole life, and the tasks the current phase
 * rewards multiply the cell's time slice (section 7). The phase follows
 * the soup's work units (section 8). With flag N on out (the sham) the
 * tasks are checked and counted as usual, but never rewarded.
 *
 * The per-cell state lives in a side table, not in struct cell, whose
 * layout core_out fixes. Cells never move between array slots, so the
 * table is indexed by the slot, a * CelArSiz + i, and grows as needed.
 * A record is valid for a live cell only: GetFreeCell rewrites it for
 * every new cell, and the checkpoint keeps the records of live cells.
 *
 * Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
 * all of it, under the terms of the Tierra license in tierra/license.h.
 */

#include "license.h"
#include "tierra.h"
#include "globals.h"

enum { T_NOT, T_NAND, T_AND, T_ORN, T_OR, T_ANDN, T_NOR, T_XOR, T_EQU };

#define SET_ALWAYS ((1u << T_NOT) | (1u << T_NAND) | (1u << T_NOR))
#define SET_A ((1u << T_AND) | (1u << T_OR) | (1u << T_XOR))
#define SET_B ((1u << T_ANDN) | (1u << T_ORN) | (1u << T_EQU))

bool WorldOn;               /* the map names inp or out */
bool WorldSham;             /* out carries flag N: no reward */
int32_t WorldBits = 18;     /* width of world values */
int32_t WorldOutMax = 16;   /* out checks per cell life */
int64_t WorldPeriod = 2000000000;   /* work units per phase, 0: static */
int64_t WorldOffset = 0;    /* phase offset in work units */
int32_t WorldMeritMax = 1024;       /* cap on merit */
int32_t WorldFactor[WORLD_NTASK] = { 2, 2, 4, 4, 8, 8, 16, 16, 32 };
/* task pools (ecology E7, ED38), off while WorldInflow is 0 */
int32_t WorldInflow = 0;    /* full bonuses per million work units, a task */
int32_t WorldPoolMax = 1000;        /* full bonuses a pool holds */
int32_t WorldTakeDiv = 100; /* a credit takes 1/WorldTakeDiv of the pool */

static WCell *wc;           /* the side table */
static size_t wcn;          /* its length in records */
/* with pools: per record the share of the full bonus each task got, in
 * thousandths; the pools in thousandths of a full bonus, and the work
 * units up to which they have been refilled */
static uint16_t (*wg)[WORLD_NTASK];
static int64_t pool[WORLD_NTASK];
static uint64_t poolwork;

static const char *const taskname[WORLD_NTASK] =
{   "NOT", "NAND", "AND", "ORN", "OR", "ANDN", "NOR", "XOR", "EQU" };

static uint32_t wmask(void)
{   return (uint32_t)((1u << WorldBits) - 1u);
}

static void wfail(const char *what)
{   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "Tierra world: %s", what);
    porterrmsg(623, (char *)(&(Fbuf[0])), 1);
}

/*
 * WorldInit - after the map is loaded (ExpInit): turn world W on if the
 *             map names inp or out, and check the parameters
 */
void WorldInit(void)
{   int32_t i;

    WorldOn = WorldSham = false;
    if (!id)
        return;
    for (i = 0; i < InstNum; i++)
        if (id[i].mnid == MN_inp || id[i].mnid == MN_out)
        {   WorldOn = true;
            if (id[i].mnid == MN_out && id[i].idf.N)
                WorldSham = true;
        }
    if (!WorldOn)
        return;
    {   int64_t o;                      /* tierra-multi's offset=N */

        if (MsWorldOffset(&o))
            WorldOffset = o;
    }
    if (WorldBits < 2 || WorldBits > 30)
        wfail("WorldBits must lie in 2..30");
    if (((int64_t)1 << (WorldBits + 1)) > (int64_t)SoupSize)
        wfail("2^(WorldBits+1) > SoupSize (range rule)");
    if (WorldOutMax < 1 || WorldOutMax > 255)
        wfail("WorldOutMax must lie in 1..255");
    if (WorldPeriod < 0 || WorldOffset < 0)
        wfail("WorldPeriod and WorldOffset must not be negative");
    if (WorldMeritMax < 1)
        wfail("WorldMeritMax must be at least 1");
    for (i = 0; i < WORLD_NTASK; i++)
        if (WorldFactor[i] < 1)
            wfail("every WorldFactor must be at least 1");
    if (WorldInflow < 0)
        wfail("WorldInflow must not be negative");
    if (WorldInflow && (WorldPoolMax < 1 || WorldPoolMax > 1000000 ||
        WorldTakeDiv < 1))
        wfail("with WorldInflow, WorldPoolMax must lie in 1..1000000 and "
            "WorldTakeDiv be at least 1");
    for (i = 0; i < WORLD_NTASK; i++)     /* a new soup: the pools full;
                                             a checkpoint replaces them */
        pool[i] = (int64_t)WorldPoolMax * 1000;
    poolwork = ExpWork;
}

/*
 * WorldCell - the record of slot (a, i), or nullptr if the table does not
 *             reach it; WorldCellNew grows the table to reach it
 */
WCell *WorldCell(uint32_t a, uint32_t i)
{   size_t k = (size_t)a * (size_t)CelArSiz + i;

    return k < wcn ? &wc[k] : nullptr;
}

WCell *WorldCellNew(uint32_t a, uint32_t i)
{   size_t k = (size_t)a * (size_t)CelArSiz + i, n;

    if (k >= wcn)
    {   n = wcn ? wcn : 1024;
        while (n <= k)
            n *= 2;
        wc = (WCell *) realloc(wc, n * sizeof(WCell));
        if (!wc)
            wfail("out of memory for the cell table");
        memset(wc + wcn, 0, (n - wcn) * sizeof(WCell));
        wg = realloc(wg, n * sizeof *wg);  /* kept with wc, pools or not */
        if (!wg)
            wfail("out of memory for the cell table");
        memset(wg + wcn, 0, (n - wcn) * sizeof *wg);
        wcn = n;
    }
    return &wc[k];
}

static uint32_t task(int t, uint32_t x, uint32_t y);

/*
 * clean - inputs in general position: the result of every task on every
 *         choice of operands is different from every input and from the
 *         result of every other task, so that a value offered by out
 *         belongs to one task only (a creature cannot earn a task by
 *         doing another that happens to give the same value)
 */
static bool clean(const uint32_t *in)
{   uint32_t v[3 + 3 + 6 * (WORLD_NTASK - 1)];
    int8_t who[3 + 3 + 6 * (WORLD_NTASK - 1)];
    int n = 0, t, i, j, p, q;

    for (i = 0; i < 3; i++)
    {   v[n] = in[i]; who[n++] = -1;
        v[n] = task(0, in[i], 0); who[n++] = 0;
    }
    for (t = 1; t < WORLD_NTASK; t++)
        for (i = 0; i < 3; i++)
            for (j = 0; j < 3; j++)
                if (i != j)
                {   v[n] = task(t, in[i], in[j]); who[n++] = (int8_t)t;
                }
    for (p = 0; p < n; p++)
        for (q = p + 1; q < n; q++)
            if (v[p] == v[q] && (who[p] != who[q] || who[p] < 0))
                return false;
    return true;
}

/*
 * WorldBirth - a cell comes to life in slot (a, i): fresh inputs in
 *              general position (clean), no out checks used, no task
 *              done
 */
void WorldBirth(uint32_t a, uint32_t i)
{   WCell *w;
    uint32_t range = wmask() - 1u;   /* values 1 .. 2^WorldBits - 2 */
    int k;

    if (!WorldOn)
        return;
    w = WorldCellNew(a, i);
    do
        for (k = 0; k < 3; k++)
            w->in[k] = 1u + (uint32_t)((ExpDraw() >> 11) % range);
    while (!clean(w->in));
    w->next = 0;
    w->outs = 0;
    w->done = 0;
    w->used = 1;
    memset(wg[w - wc], 0, sizeof wg[0]);
}

/*
 * WorldRewarded - the tasks the current phase rewards
 */
uint32_t WorldRewarded(void)
{   uint64_t k = 0;

    if (WorldPeriod > 0)
        k = (ExpWork + (uint64_t)WorldOffset) / (uint64_t)WorldPeriod;
    return SET_ALWAYS | ((k & 1) ? SET_B : SET_A);
}

int64_t WorldPhase(void)
{   return WorldPeriod > 0 ?
        (int64_t)((ExpWork + (uint64_t)WorldOffset) / (uint64_t)WorldPeriod)
        : 0;
}

/* ---- task pools (ED38) ---- */

/* refill the pools with the inflow of the work units since the last time;
 * exact, whatever the steps: the inflow up to work w is
 * WorldInflow * w / 1000 thousandths */
static void refill(void)
{   int64_t add;
    int t;

    if (ExpWork <= poolwork)
        return;
    add = (int64_t)((uint64_t)WorldInflow * ExpWork / 1000u -
        (uint64_t)WorldInflow * poolwork / 1000u);
    poolwork = ExpWork;
    for (t = 0; t < WORLD_NTASK; t++)
    {   pool[t] += add;
        if (pool[t] > (int64_t)WorldPoolMax * 1000)
            pool[t] = (int64_t)WorldPoolMax * 1000;
    }
}

/*
 * WorldPoolTake - cell record w was newly credited the tasks got: for each
 *                 task rewarded now it takes min(1, R / WorldTakeDiv) of
 *                 the task's pool R; any other task gets 0
 */
void WorldPoolTake(WCell *w, uint32_t got)
{   uint32_t rew;
    int64_t a;
    int t;

    if (!WorldInflow || !got)
        return;
    refill();
    rew = WorldRewarded();
    for (t = 0; t < WORLD_NTASK; t++)
        if (got & (1u << t))
        {   a = 0;
            if (rew & (1u << t))
            {   a = pool[t] / WorldTakeDiv;
                if (a > 1000)
                    a = 1000;
                pool[t] -= a;
            }
            wg[w - wc][t] = (uint16_t)a;
        }
}

/* the share of the full bonus that record w got for task t, thousandths */
uint32_t WorldGain(const WCell *w, int t)
{   return WorldInflow && w ? wg[w - wc][t] : 0;
}

/*
 * WorldPoolWrite - the pools section of core_out (checkpoint.c), after the
 *                  world section and only with pools: "WPOL", u32 bytes
 *                  after it, u64 work refilled to, the nine pools (u64,
 *                  thousandths), u32 n, then n records of u32 a, u32 i
 *                  and the nine gains (u16), for the live cells of the
 *                  world section
 */
void WorldPoolWrite(void (*u16)(uint16_t), void (*u32)(uint32_t),
    void (*u64)(uint64_t), void (*bytes)(const void *, size_t))
{   uint32_t n = 0;
    int32_t i, j;
    WCell *w;
    int t;

    for (i = 0; i < NumCelAr; i++)
        for (j = 0; j < CelArSiz; j++)
            if (cells[i][j].ld && (w = WorldCell((uint32_t)i, (uint32_t)j))
                && w->used)
                n++;
    bytes("WPOL", 4);
    u32(8 + 8 * WORLD_NTASK + 4 + n * (8 + 2 * WORLD_NTASK));
    u64(poolwork);
    for (t = 0; t < WORLD_NTASK; t++)
        u64((uint64_t)pool[t]);
    u32(n);
    for (i = 0; i < NumCelAr; i++)
        for (j = 0; j < CelArSiz; j++)
            if (cells[i][j].ld && (w = WorldCell((uint32_t)i, (uint32_t)j))
                && w->used)
            {   u32((uint32_t)i);
                u32((uint32_t)j);
                for (t = 0; t < WORLD_NTASK; t++)
                    u16(wg[w - wc][t]);
            }
}

/* WorldPoolRead - the pools section (after the "WPOL" tag) */
void WorldPoolRead(uint16_t (*u16)(void), uint32_t (*u32)(void),
    uint64_t (*u64)(void), void (*fail)(const char *))
{   uint32_t len, n, a, e;
    WCell *w;
    int t;

    len = u32();
    poolwork = u64();
    for (t = 0; t < WORLD_NTASK; t++)
        pool[t] = (int64_t)u64();
    n = u32();
    if (len != 8 + 8 * WORLD_NTASK + 4 + n * (8 + 2 * WORLD_NTASK))
        fail("pools section of the wrong length");
    for (; n; n--)
    {   a = u32();
        e = u32();
        w = a < (uint32_t)NumCelAr && e < (uint32_t)CelArSiz ?
            WorldCell(a, e) : nullptr;
        if (!w || !w->used)
        {   fail("pool gains for a slot without world state");
            return;
        }
        for (t = 0; t < WORLD_NTASK; t++)
            wg[w - wc][t] = u16();
    }
}

/* a pool's level in thousandths of a full bonus (the observer) */
int64_t WorldPool(int t)
{   return pool[t];
}

/* the merit of cell cp with pools, in thousandths: the product over the
 * rewarded tasks of 1 + (F - 1) a, a the cell's gain, or in a colony the
 * largest gain of a member who did the task (EcoTaskGains) */
static int64_t merit1000(Pcells cp, const WCell *w)
{   uint32_t g[WORLD_NTASK] = { 0 };
    uint32_t rew = WorldRewarded();
    int64_t m = 1000;
    int t;

    if (EcoColonies)
        EcoTaskGains(cp, g);
    else
        for (t = 0; t < WORLD_NTASK; t++)
            if (w->done & (1u << t))
                g[t] = wg[w - wc][t];
    for (t = 0; t < WORLD_NTASK; t++)
        if ((rew & (1u << t)) && g[t])
        {   m = m * (1000 + (int64_t)(WorldFactor[t] - 1) * g[t]) / 1000;
            if (m >= (int64_t)WorldMeritMax * 1000)
                return (int64_t)WorldMeritMax * 1000;
        }
    return m;
}

/*
 * WorldMerit - the factor on the time slice of cell cp (with pools
 *              rounded down, at least 1; WorldSlice uses thousandths)
 */
int32_t WorldMerit(Pcells cp)
{   WCell *w;
    uint32_t done;
    int64_t m = 1;
    int t;

    if (!WorldOn || WorldSham)
        return 1;
    if (WorldInflow)
    {   w = WorldCell(cp->q.htis.a, cp->q.htis.i);
        if (!w || !w->used)
            return 1;
        m = merit1000(cp, w) / 1000;
        return m < 1 ? 1 : (int32_t)m;
    }
    w = WorldCell(cp->q.htis.a, cp->q.htis.i);
    if (!w || !w->used)
        return 1;
    /* ecology E: the union of the colony's tasks (ED6) */
    done = (EcoColonies ? EcoTasks(cp) : w->done) & WorldRewarded();
    for (t = 0; t < WORLD_NTASK && done; t++)
        if (done & (1u << t))
        {   m *= WorldFactor[t];
            if (m >= WorldMeritMax)
                return WorldMeritMax;
        }
    return (int32_t)m;
}

/*
 * WorldSlice - the time slice of the current cell, with its merit
 */
int32_t WorldSlice(int32_t size_slice)
{   int64_t s;
    WCell *w;

    if (WorldInflow && WorldOn && !WorldSham &&
        (w = WorldCell(ce->q.htis.a, ce->q.htis.i)) && w->used)
        s = (int64_t)size_slice * merit1000(ce, w) / 1000;
    else
        s = (int64_t)size_slice * WorldMerit(ce);

    return s > INT32_MAX / 4 ? INT32_MAX / 4 : (int32_t)s;
}

/*
 * task - the result of task t on inputs x, y, masked
 */
static uint32_t task(int t, uint32_t x, uint32_t y)
{   uint32_t r = 0;

    switch (t)
    {   case T_NOT:  r = ~x; break;
        case T_NAND: r = ~(x & y); break;
        case T_AND:  r = x & y; break;
        case T_ORN:  r = x | ~y; break;
        case T_OR:   r = x | y; break;
        case T_ANDN: r = x & ~y; break;
        case T_NOR:  r = ~(x | y); break;
        case T_XOR:  r = x ^ y; break;
        case T_EQU:  r = ~(x ^ y); break;
    }
    return r & wmask();
}

/*
 * WorldMatch - the tasks whose result on the inputs of w is v, all nine,
 *              done or not; 0 by the echo rule (also try, ecology E)
 */
uint32_t WorldMatch(const WCell *w, uint32_t v)
{   uint32_t got = 0;
    int t, i, j;

    v &= wmask();
    for (i = 0; i < 3; i++)
        if (v == w->in[i])
            return 0;               /* the echo rule */
    for (i = 0; i < 3; i++)
    {   if (v == task(T_NOT, w->in[i], 0))
            got |= 1u << T_NOT;
        for (j = 0; j < 3; j++)
        {   if (i == j)
                continue;
            for (t = T_NAND; t < WORLD_NTASK; t++)
                if (v == task(t, w->in[i], w->in[j]))
                    got |= 1u << t;
        }
    }
    return got;
}

/*
 * WorldCheck - out: offer value v of cell w (section 6 of the design);
 *              returns the tasks newly done
 */
uint32_t WorldCheck(WCell *w, uint32_t v)
{   uint32_t got;
    int t;

    if (w->outs >= WorldOutMax)
        return 0;
    w->outs++;
    got = WorldMatch(w, v) & ~(uint32_t)w->done;
    w->done |= (uint16_t)got;
    WorldPoolTake(w, got);
    for (t = 0; t < WORLD_NTASK; t++)
        if (got & (1u << t))
            ExpCount[EXP_TASK0 + t]++;
    return got;
}

/* ---- instructions (map entries in soup_in.h) ---- */

/* nand - cx = ~(ax & bx), low WorldBits bits (decode dec1d2s) */
void nand(void)
{   *(is.dreg) = (Reg)(~((uint32_t)is.sval & (uint32_t)is.sval2) & wmask());
    DoMods();
    DoFlags();
}

static WCell *cur(void)
{   WCell *w = WorldCell(ce->q.htis.a, ce->q.htis.i);

    if (!w || !w->used)
        wfail("a live cell without world state");
    return w;
}

/* inp - the register of the map gets the cell's next input (decode prndD) */
void inp(void)
{   WCell *w = cur();

    ExpCount[EXP_INP]++;
    *(is.dreg) = (Reg)w->in[w->next];
    w->next = (uint8_t)((w->next + 1) % 3);
    DoFlags();
}

/* out - offer the register of the map to the world (decode prndD); with
 *       ecology E the tasks got join the colony's union, and, for an out
 *       in an artifact, the layer's tasks too (ecology.c) */
void out(void)
{   uint32_t got;

    ExpCount[EXP_OUT]++;
    got = WorldCheck(cur(), (uint32_t)*(is.dreg));
    if (EcoOn)
        EcoCredit(ce, got);
    if (EcoArtifacts && got)
        EcoRoyalty(ce, got);    /* out in an artifact (ED29) */
}

/* the sham is the same instruction; WorldMerit gives no reward with it */
void outsham(void)
{   out();
}

/* ---- soup-file variables (GetAVar, WriteSoup) ---- */

/*
 * WorldVar - one World* line of a soup file, or a monitor request for
 *            one; returns 1 if the name is a world variable
 */
int32_t WorldVar(const int8_t *data, int32_t alterflag, int32_t MonReq)
{   const char *d = (const char *)data;
    long long ll;

#define WVAR_I(NAME, VAR) \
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
#define WVAR_L(NAME, VAR) \
    if (!strncmp(d, NAME, sizeof(NAME) - 1)) \
    {   if (MonReq) \
        {   tstrcpy((char *)vqu.name, NAME, TARRAYSIZE(vqu.name)); \
            tsnprintf((char *)vqu.value, TARRAYSIZE(vqu.value), "%lld", \
                (long long)(VAR)); \
        } \
        else if (alterflag && sscanf(d, NAME " = %lld", &ll) == 1) \
            (VAR) = (int64_t)ll; \
        vqu.type = 'd'; \
        vqu.d = (double)(VAR); \
        return 1; \
    }

    WVAR_I("WorldBits", WorldBits)
    WVAR_I("WorldOutMax", WorldOutMax)
    WVAR_I("WorldMeritMax", WorldMeritMax)
    WVAR_I("WorldInflow", WorldInflow)
    WVAR_I("WorldPoolMax", WorldPoolMax)
    WVAR_I("WorldTakeDiv", WorldTakeDiv)
    WVAR_L("WorldPeriod", WorldPeriod)
    WVAR_L("WorldOffset", WorldOffset)
    if (!strncmp(d, "WorldFactor", 11))
    {   int f[WORLD_NTASK], k, n;

        if (MonReq)
        {   tstrcpy((char *)vqu.name, "WorldFactor", TARRAYSIZE(vqu.name));
            n = 0;
            vqu.value[0] = 0;
            for (k = 0; k < WORLD_NTASK; k++)
                n += snprintf((char *)vqu.value + n,
                    (size_t)(TARRAYSIZE(vqu.value) - n), k ? " %d" : "%d",
                    (int)WorldFactor[k]);
        }
        else if (alterflag)
        {   if (sscanf(d, "WorldFactor = %d %d %d %d %d %d %d %d %d",
                &f[0], &f[1], &f[2], &f[3], &f[4], &f[5], &f[6], &f[7],
                &f[8]) != WORLD_NTASK)
                return 0;
            for (k = 0; k < WORLD_NTASK; k++)
                WorldFactor[k] = f[k];
        }
        vqu.type = 's';
        vqu.s = vqu.value;
        return 1;
    }
#undef WVAR_I
#undef WVAR_L
    return 0;
}

/* WorldWriteVars - the world variables, in soup_out (only with WorldOn) */
void WorldWriteVars(FILE *ouf)
{   int k;

    if (!WorldOn)
        return;
    tfprintf(ouf, "WorldBits = %d\n", WorldBits);
    tfprintf(ouf, "WorldOutMax = %d\n", WorldOutMax);
    tfprintf(ouf, "WorldPeriod = %lld\n", (long long)WorldPeriod);
    tfprintf(ouf, "WorldOffset = %lld\n", (long long)WorldOffset);
    tfprintf(ouf, "WorldMeritMax = %d\n", WorldMeritMax);
    tfprintf(ouf, "WorldFactor =");
    for (k = 0; k < WORLD_NTASK; k++)
        tfprintf(ouf, " %d", WorldFactor[k]);
    tfprintf(ouf, "\n");
    if (WorldInflow)      /* task pools (ED38): only when on */
    {   tfprintf(ouf, "WorldInflow = %d\n", WorldInflow);
        tfprintf(ouf, "WorldPoolMax = %d\n", WorldPoolMax);
        tfprintf(ouf, "WorldTakeDiv = %d\n", WorldTakeDiv);
    }
}

const char *WorldTaskName(int t)
{   return t >= 0 && t < WORLD_NTASK ? taskname[t] : "?";
}
