/*
 * agora.c - the agora: code shared by the soups of a multi-soup run
 *
 * docs/agora-sketch.md is the design; docs/agora-plan.md the plan.
 * tierra-multi configures it (an "agora" line of run.conf, through the
 * shared memory, multisoup.c); without that line AgoraOn is false and
 * nothing here runs.
 *
 * Each soup reserves the last AgoraSize slots of its soup, the block, and
 * holds a mirror of the agora in it: every entry's code at its place, and
 * an artifact record marked as the agora's (ecology.c). The table of
 * entries is the same in every soup; it changes only at the epoch
 * barrier, and every soup publishes a hash of it and of its block there,
 * so that a difference stops the run (MsAgoraCheck in multisoup.c).
 *
 * Step A2: the block, the mirror and its records, seeding from the
 * genebank (agora-seed), the fallback search (AD5), the uses, the
 * self-check and the AGOR section. Step A3: promotion (AD2, AD8) and
 * the quota (AD3, AD6) at the barrier, AgoraUpdate.
 *
 * Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
 * all of it, under the terms of the Tierra license in tierra/license.h.
 */

#include "license.h"
#include "tierra.h"
#include "globals.h"
#include "multisoup.h"

bool AgoraOn;               /* tierra-multi's agora line */
bool AgoraSham;             /* AD10: the block stays empty */
bool AgoraFresh;            /* the soup is new, not resumed (tsetup.c) */
int32_t AgoraSize;          /* slots of the block (AD7) */
int32_t AgoraMaxEntries;    /* entries at most */
int32_t AgoraPromote;       /* uses before promotion (AD8, step A3) */
int32_t AgoraHalfLife;      /* epochs: u halves (AD6, step A3) */
int32_t AgoraFloor;         /* the least share of a soup (AD6, step A3) */

typedef struct
{   uint32_t aid;           /* entry number, the same in every soup */
    uint32_t origin;        /* the soup that published it */
    int32_t place;          /* offset in the block */
    int32_t size;
    uint32_t hash;          /* FNV-1a 32 of the code */
    uint64_t u;             /* uses by the other soups, decayed (A3) */
    uint32_t epoch;         /* the barrier it entered at */
    uint32_t uses;          /* this soup's uses in this epoch */
    uint64_t usesum;        /* and in the run */
    Instruction *code;      /* its code, also in the sham */
    Pcells rec;             /* its record in this soup, or nullptr */
} AgEntry;

static AgEntry *ent;        /* the entries, in aid order */
static int32_t nent;
static uint32_t nextaid = 1;
static uint32_t nsoup, soupidx;

/* what the barriers did, for the AGOR section and the tests */
static uint32_t npromo;     /* promotions entered */
static uint32_t ndup;       /* dropped: the same code is an entry */
static uint32_t nbig;       /* dropped: larger than the soup's share */
static uint32_t nfull;      /* dropped: no entry of the soup to free */
static uint32_t nevict;     /* entries that left */
static uint32_t ncompact;   /* compactions of the block */
static uint32_t lastbarrier;            /* the last update's barrier */
static uint64_t ushare[MS_MAXSOUPS];    /* its u by soup */
static int64_t sshare[MS_MAXSOUPS];     /* and its shares */

/* the fallback index: for templates of 1..IDX_MAX instructions, the
 * first address (in aid order, then by address) where the complement of
 * each pattern starts; bit k of a pattern is 1 for Nop1 at position k */
#define IDX_MAX 16
static int32_t *first;      /* [(1 << s) + pattern], or -1 */

static void afail(const char *what)
{   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "Tierra agora: %s", what);
    porterrmsg(633, (char *)(&(Fbuf[0])), 1);
}

/* the first slot of the block */
static int32_t base(void)
{   return SoupSize - AgoraSize;
}

/*
 * AgoraConfigure - multisoup.c, before the soup is set up: the run's
 *                  parameters (0 size: off)
 */
void AgoraConfigure(uint32_t size, uint32_t entries, uint32_t promote,
    uint32_t halflife, uint32_t floor, bool sham, uint32_t nsoups,
    uint32_t me)
{   AgoraOn = size > 0;
    AgoraSize = (int32_t)size;
    AgoraMaxEntries = (int32_t)entries;
    AgoraPromote = (int32_t)promote;
    AgoraHalfLife = (int32_t)halflife;
    AgoraFloor = (int32_t)(floor ? floor : nsoups ? size / (4 * nsoups) : 0);
    AgoraSham = sham;
    nsoup = nsoups;
    soupidx = me;
}

/* MemInit: slots kept out of the allocator's tree */
int32_t AgoraReserved(void)
{   return AgoraOn ? AgoraSize : 0;
}

/* is soup address a in the block? */
bool AgoraIn(int32_t a)
{   return AgoraOn && a >= base() && a < SoupSize;
}

/* ---- the mirror ---- */

static void index_entry(const AgEntry *g)
{   int32_t x, k, s, run;
    uint32_t pat;

    for (x = 0; x < g->size; x++)
    {   for (run = 0; x + run < g->size && run < IDX_MAX &&
            (g->code[x + run] == Nop0 || g->code[x + run] == Nop1); run++)
            ;
        for (s = 1, pat = 0; s <= run; s++)
        {   if (g->code[x + s - 1] == Nop1)
                pat |= 1u << (s - 1);
            k = (1 << s) + (int32_t)pat;
            if (first[k] < 0)
                first[k] = base() + g->place + x;
        }
    }
}

/* rebuild the index from the entries; the sham has none */
static void reindex(void)
{   int32_t k;

    if (!first)
    {   first = (int32_t *) malloc(sizeof *first << (IDX_MAX + 1));
        if (!first)
            afail("out of memory for the index");
    }
    for (k = 0; k < 1 << (IDX_MAX + 1); k++)
        first[k] = -1;
    if (!AgoraSham)
        for (k = 0; k < nent; k++)
            index_entry(&ent[k]);
}

/* write entry g into the block and give it a record */
static void mirror(AgEntry *g)
{   Mem m;

    g->rec = nullptr;
    if (AgoraSham)
        return;
    m.p = base() + g->place;
    m.s = g->size;
    memcpy(soup + m.p, g->code, (size_t)g->size * sizeof *g->code);
    g->rec = EcoAgoraRecord(m, g->aid, g->origin);
}

/* the first place of the block where size s fits, or -1 */
static int32_t fit(int32_t s)
{   int32_t p = 0, k, moved = 1;

    while (moved)
    {   moved = 0;
        for (k = 0; k < nent; k++)
            if (p < ent[k].place + ent[k].size && ent[k].place < p + s)
            {   p = ent[k].place + ent[k].size;
                moved = 1;
            }
    }
    return p + s <= AgoraSize ? p : -1;
}

/* a new entry of code c (n instructions) from soup origin; false if
 * it does not fit */
static bool agadd(const Instruction *c, int32_t n, uint32_t origin,
    uint32_t epoch)
{   AgEntry *g;
    uint32_t h = 2166136261u;
    int32_t p, k;

    if (nent >= AgoraMaxEntries || n < 1 || (p = fit(n)) < 0)
        return false;
    ent = (AgEntry *) realloc(ent, (size_t)(nent + 1) * sizeof *ent);
    if (!ent)
        afail("out of memory for the entries");
    g = &ent[nent++];
    memset(g, 0, sizeof *g);
    g->code = (Instruction *) malloc((size_t)n * sizeof *c);
    if (!g->code)
        afail("out of memory for an entry");
    memcpy(g->code, c, (size_t)n * sizeof *c);
    for (k = 0; k < n; k++)
    {   h ^= (uint8_t)c[k];
        h *= 16777619u;
    }
    g->aid = nextaid++;
    g->origin = origin;
    g->place = p;
    g->size = n;
    g->hash = h;
    g->epoch = epoch;
    mirror(g);
    return true;
}

/* take entry g out of the mirror: its record freed, its slots 0 */
static void unmirror(AgEntry *g)
{   if (g->rec)
        EcoAgoraFree(g->rec);
    g->rec = nullptr;
    if (!AgoraSham)
        memset(soup + base() + g->place, 0,
            (size_t)g->size * sizeof *soup);
}

/* entry k leaves the agora */
static void evict(int32_t k)
{   unmirror(&ent[k]);
    free(ent[k].code);
    memmove(&ent[k], &ent[k + 1], (size_t)(nent - k - 1) * sizeof *ent);
    nent--;
    nevict++;
}

/* every entry to the start of the block, in aid order (sketch 7.1) */
static void compact(void)
{   int32_t k, p = 0;

    for (k = 0; k < nent; k++)
        unmirror(&ent[k]);
    for (k = 0; k < nent; k++)
    {   ent[k].place = p;
        p += ent[k].size;
        mirror(&ent[k]);
    }
    ncompact++;
}

/* the slots of soup s's entries */
static int64_t used(uint32_t s)
{   int64_t n = 0;
    int32_t k;

    for (k = 0; k < nent; k++)
        if (ent[k].origin == s)
            n += ent[k].size;
    return n;
}

/* soup s's entry with the least u, the oldest on ties; -1 if none */
static int32_t least(uint32_t s)
{   int32_t k, m = -1;

    for (k = 0; k < nent; k++)
        if (ent[k].origin == s && (m < 0 || ent[k].u < ent[m].u))
            m = k;
    return m;
}

/* is code c of n instructions already an entry? */
static bool known(const Instruction *c, int32_t n, uint32_t h)
{   int32_t k;

    for (k = 0; k < nent; k++)
        if (ent[k].hash == h && ent[k].size == n &&
            !memcmp(ent[k].code, c, (size_t)n * sizeof *c))
            return true;
    return false;
}

/*
 * AgoraUpdate - after the barrier (multisoup.c), in every soup the same:
 *               from the publications of soups 0..n-1, the uses (and
 *               their decay every AgoraHalfLife barriers), the shares,
 *               the entries over a share, then the promotions in soup
 *               and publication order (docs/agora-sketch.md, 7 to 9)
 */
void AgoraUpdate(const MsAgPub *const pub[], uint32_t n, uint32_t barrier)
{   uint64_t u[MS_MAXSOUPS] = { 0 }, all = 0;
    int64_t share[MS_MAXSOUPS];
    int32_t k, before = nent;
    uint32_t s, j, aid0 = nextaid;
    bool changed = false;

    for (k = 0; k < nent; k++)
        for (s = 0; s < n; s++)
            if (s != ent[k].origin && (uint32_t)k < pub[s]->nuses)
                ent[k].u += pub[s]->uses[k];
    if (barrier % (uint32_t)AgoraHalfLife == 0)
        for (k = 0; k < nent; k++)
            ent[k].u >>= 1;
    for (k = 0; k < nent; k++)
        if (ent[k].origin < n)
        {   u[ent[k].origin] += ent[k].u;
            all += ent[k].u;
        }
    for (s = 0; s < n; s++)
        share[s] = all ? AgoraFloor + (int64_t)((unsigned __int128)
            (uint64_t)(AgoraSize - (int64_t)n * AgoraFloor) * u[s] / all) :
            AgoraSize / (int64_t)n;
    lastbarrier = barrier;
    for (s = 0; s < n; s++)
    {   ushare[s] = u[s];
        sshare[s] = share[s];
    }
    for (s = 0; s < n; s++)
        while (used(s) > share[s])
        {   evict(least(s));
            changed = true;
        }
    for (s = 0; s < n; s++)
    {   const uint8_t *d = pub[s]->data;
        uint32_t off = 0, size, h;

        for (j = 0; j < pub[s]->count && off + 8 <= pub[s]->used; j++)
        {   const Instruction *c;
            int32_t m, p;

            memcpy(&size, d + off, 4);
            memcpy(&h, d + off + 4, 4);
            if (off + 8 + size > pub[s]->used)
                break;
            c = (const Instruction *)(d + off + 8);
            off += 8 + size;
            if (known(c, (int32_t)size, h))
            {   ndup++;
                continue;
            }
            if ((int64_t)size > share[s])
            {   nbig++;
                continue;
            }
            while ((used(s) + size > share[s] || nent >= AgoraMaxEntries)
                && (m = least(s)) >= 0)
            {   evict(m);
                changed = true;
            }
            if (used(s) + size > share[s] || nent >= AgoraMaxEntries)
            {   nfull++;
                continue;
            }
            if ((p = fit((int32_t)size)) < 0)
                compact();
            if (!agadd(c, (int32_t)size, s, barrier))
            {   nfull++;    /* cannot happen: the shares sum to at most
                               the size */
                continue;
            }
            npromo++;
            changed = true;
        }
    }
    if (changed || nent != before || nextaid != aid0)
        reindex();
}

/* multisoup.c, before the barrier: this soup's uses of each entry in
 * this epoch, in table order; the number of entries */
int32_t AgoraUses(uint32_t *uses, int32_t max)
{   int32_t k;

    for (k = 0; k < nent && k < max; k++)
        uses[k] = ent[k].uses;
    return k;
}

/*
 * AgoraStart - after the soup is set up (main, after GetSoup): check the
 *              soup, enter the seeds (genotypes of this soup's genebank,
 *              of origin 0) and build the mirror
 */
void AgoraStart(const char (*seed)[32], uint32_t nseed)
{   uint32_t k;

    if (!AgoraOn)
        return;
    if (!AgoraFresh)
        afail("a multi-soup run with the agora cannot be resumed");
    if (nsoup < 2)
        afail("the agora needs two soups or more");
    if (!EcoArtifacts)
        afail("the agora needs ecology E with artifacts (lay without N)");
    if (!IsBit(MemModeProt, 1))
        afail("the agora needs MemModeProt with the write bit (2)");
    if (AgoraSize < 1 || (int64_t)AgoraSize * 2 >= SoupSize)
        afail("the block must be smaller than half the soup");
    if (AgoraMaxEntries < 1 || AgoraPromote < 1 || AgoraHalfLife < 1 ||
        AgoraFloor < 0 || (int64_t)AgoraFloor * nsoup > AgoraSize)
        afail("entries, promote and halflife must be at least 1, and "
            "N x floor at most the size");
    for (k = 0; k < nseed; k++)
    {   GList *g = GetAGen((int8_t *)seed[k]);
        int32_t size = 0;

        if (!g || sscanf(seed[k], "%d", &size) != 1 || size < 1)
            afail("an agora-seed genotype is not in the genebank");
        if (!agadd(g->genome, size, 0, 0))
            afail("the agora-seed genotypes do not fit the agora");
        FreeGen(g);
    }
    reindex();
}

/*
 * AgoraRestore - every record was cleared (the soup died, ReapBookeep,
 *                after EcoReset): the entries get records again; the
 *                block was never freed, so the code is still there
 */
void AgoraRestore(void)
{   int32_t k;

    if (!AgoraOn)
        return;
    for (k = 0; k < nent; k++)
        mirror(&ent[k]);
}

/* ---- the fallback search (AD5) ---- */

/*
 * AgoraFind - ctemplate and E's search found no complement of the
 *             template of s instructions at o within their limit: the
 *             first address in the agora's entries where it starts (in
 *             aid order, then by address, wholly inside one entry), or -1
 */
int32_t AgoraFind(int32_t o, int32_t s)
{   uint32_t pat = 0;
    int32_t k, x, i;

    if (!AgoraOn || AgoraSham || s < 1)
        return -1;
    for (i = 0; i < s; i++)
    {   Instruction t = soup[ad(o + i)];

        if (t == Nop0)
            pat |= i < IDX_MAX ? 1u << i : 0;   /* the complement: Nop1 */
        else if (t != Nop1)
            return -1;
    }
    if (s <= IDX_MAX)
        return first[(1 << s) + (int32_t)pat];
    for (k = 0; k < nent; k++)
        for (x = 0; x + s <= ent[k].size; x++)
        {   for (i = 0; i < s && soup[ad(o + i)] +
                ent[k].code[x + i] == NopS; i++)
                ;
            if (i == s)
                return base() + ent[k].place + x;
        }
    return -1;
}

/* ---- uses (sketch section 6) ---- */

/* entry aid was used (ecology.c, artuse) */
void AgoraUsed(uint32_t aid)
{   int32_t lo = 0, hi = nent - 1, m;

    while (lo <= hi)    /* entries are in aid order */
    {   m = (lo + hi) / 2;
        if (ent[m].aid == aid)
        {   ent[m].uses++;
            ent[m].usesum++;
            return;
        }
        if (ent[m].aid < aid)
            lo = m + 1;
        else
            hi = m - 1;
    }
}

/* ---- the barrier (sketch section 7) ---- */

/*
 * AgoraHash - FNV-1a 64 of the table (aid, origin, place, size, hash,
 *             u of every entry) and of the block: the same in every soup
 */
uint64_t AgoraHash(void)
{   uint64_t h = 14695981039346656037ull;
    int32_t k, x;

#define MIX(v) do { uint64_t v_ = (uint64_t)(v); int b_; \
        for (b_ = 0; b_ < 8; b_++) \
        {   h ^= (uint8_t)(v_ >> (8 * b_)); h *= 1099511628211ull; } \
    } while (0)
    MIX(nent);
    for (k = 0; k < nent; k++)
    {   MIX(ent[k].aid); MIX(ent[k].origin); MIX(ent[k].place);
        MIX(ent[k].size); MIX(ent[k].hash); MIX(ent[k].u);
    }
#undef MIX
    for (x = base(); x < SoupSize; x++)
    {   h ^= (uint8_t)soup[x];
        h *= 1099511628211ull;
    }
    return h;
}

/* the soups' agoras differ: stop */
void AgoraMismatch(void)
{   afail("the soups' agoras differ at the barrier");
}

/* the epoch ended: this soup's uses of the epoch start again (A3
 * publishes them first) */
void AgoraEpoch(void)
{   int32_t k;

    for (k = 0; k < nent; k++)
        ent[k].uses = 0;
}

/* ---- checkpoint (sketch section 10) ---- */

/*
 * AgoraCheckpointWrite - "AGOR", u32 length of the rest, the parameters
 *                        (size, entries, promote, halflife, floor, sham),
 *                        u32 the next aid, the counters (promotions,
 *                        dropped as duplicate, as too big, as no room;
 *                        entries that left; compactions), u32 n, then
 *                        per entry: aid,
 *                        origin, place, size, hash, u64 u, epoch, u64
 *                        this soup's uses in the run. For analysis: a
 *                        checkpoint with it is not read (a multi-soup run
 *                        cannot be resumed).
 */
void AgoraCheckpointWrite(void (*u32)(uint32_t), void (*u64)(uint64_t),
    void (*bytes)(const void *, size_t))
{   int32_t k;

    bytes("AGOR", 4);
    u32((uint32_t)(4 * 14 + (size_t)nent * 40));
    u32((uint32_t)AgoraSize);
    u32((uint32_t)AgoraMaxEntries);
    u32((uint32_t)AgoraPromote);
    u32((uint32_t)AgoraHalfLife);
    u32((uint32_t)AgoraFloor);
    u32(AgoraSham);
    u32(nextaid);
    u32(npromo);
    u32(ndup);
    u32(nbig);
    u32(nfull);
    u32(nevict);
    u32(ncompact);
    u32((uint32_t)nent);
    for (k = 0; k < nent; k++)
    {   u32(ent[k].aid);
        u32(ent[k].origin);
        u32((uint32_t)ent[k].place);
        u32((uint32_t)ent[k].size);
        u32(ent[k].hash);
        u64(ent[k].u);
        u32(ent[k].epoch);
        u64(ent[k].usesum);
    }
}

/*
 * AgoraFrame - the observer's AGORA frame (docs/observer.md): u32 on (0:
 *              nothing follows); u32 size, entries, promote, halflife,
 *              floor, sham; u32 soups, this soup, the last update's
 *              barrier, the block's first address; the six counters of
 *              AGOR; per soup u64 u, u32 share, u32 slots used; u32 n,
 *              then per entry 48 bytes: u32 aid, origin, place, size,
 *              hash, barrier entered, u64 u, u32 this soup's uses in this
 *              epoch, u64 in the run, u32 its record's slot plus 1 (0:
 *              none, the sham)
 */
void AgoraFrame(void *ctx, void (*w32)(void *, uint32_t),
    void (*w64)(void *, uint64_t))
{   uint32_t s;
    int32_t k;

    w32(ctx, AgoraOn);
    if (!AgoraOn)
        return;
    w32(ctx, (uint32_t)AgoraSize);
    w32(ctx, (uint32_t)AgoraMaxEntries);
    w32(ctx, (uint32_t)AgoraPromote);
    w32(ctx, (uint32_t)AgoraHalfLife);
    w32(ctx, (uint32_t)AgoraFloor);
    w32(ctx, AgoraSham);
    w32(ctx, nsoup);
    w32(ctx, soupidx);
    w32(ctx, lastbarrier);
    w32(ctx, (uint32_t)base());
    w32(ctx, npromo);
    w32(ctx, ndup);
    w32(ctx, nbig);
    w32(ctx, nfull);
    w32(ctx, nevict);
    w32(ctx, ncompact);
    for (s = 0; s < nsoup; s++)
    {   w64(ctx, ushare[s]);
        w32(ctx, (uint32_t)(lastbarrier ? sshare[s] :
            AgoraSize / (int32_t)nsoup));
        w32(ctx, (uint32_t)used(s));
    }
    w32(ctx, (uint32_t)nent);
    for (k = 0; k < nent; k++)
    {   const AgEntry *g = &ent[k];

        w32(ctx, g->aid);
        w32(ctx, g->origin);
        w32(ctx, (uint32_t)g->place);
        w32(ctx, (uint32_t)g->size);
        w32(ctx, g->hash);
        w32(ctx, g->epoch);
        w64(ctx, g->u);
        w32(ctx, g->uses);
        w64(ctx, g->usesum);
        w32(ctx, g->rec ? g->rec->q.htis.a * (uint32_t)CelArSiz +
            g->rec->q.htis.i + 1 : 0);
    }
}

/* the observer and the tests: the number of entries, and entry k */
int32_t AgoraEntries(void)
{   return AgoraOn ? nent : 0;
}

bool AgoraEntry(int32_t k, uint32_t *aid, uint32_t *origin, int32_t *place,
    int32_t *size, uint64_t *u, uint64_t *usesum)
{   if (k < 0 || k >= nent)
        return false;
    *aid = ent[k].aid;
    *origin = ent[k].origin;
    *place = ent[k].place;
    *size = ent[k].size;
    *u = ent[k].u;
    *usesum = ent[k].usesum;
    return true;
}

/* the observer's EMAP: the record of entry k, nullptr for none (sham) */
Pcells AgoraRecord(int32_t k)
{   return k >= 0 && k < nent ? ent[k].rec : nullptr;
}
