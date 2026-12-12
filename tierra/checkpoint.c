/* checkpoint.c - the C23 checkpoint, core_out (Phase 3, step 6b; D11, D13)
 *
 * core_out holds the state of a run that soup_out (text) and the genebank
 * files do not: the soup, the RNG, the cells with their CPUs and buffers,
 * the free-memory tree and the list of .tmp files. V6.02 wrote it as a raw
 * memory dump, with pointers and struct padding. This format writes every
 * field on its own, little-endian, without padding:
 *
 *   header   "TIERRACK", version, header length, and the build sizes that
 *            the rest depends on (SoupSize, cell arrays, registers, ...)
 *   soup     SoupSize bytes, one per instruction
 *   rng      TrandArray, 98 IEEE 754 doubles
 *            (soup and rng are at fixed offsets, for tools/ref-hash)
 *   lo       always, also with DiskOut = 0 (K1)
 *   is       the scalar fields of the decode state; its pointers are not
 *            saved and are null after a load
 *   cells    every cell: pointers become offsets into the soup or indices
 *            into the arrays they point into, and the buffers they point
 *            to follow with their contents; then the cell's thread
 *            analysis data, in its own XDR format (WriteThrdAnaDat)
 *   free     the MemFr nodes of the soup allocator
 *   tmpl     the list of .tmp files
 *   stats    MaxPropPop and MaxPropInst of every genotype in the RAM bank,
 *            in full precision; the .gen index keeps them only as short
 *            x 10000 (K2). Applied by CheckpointStats after ReadGeneBank.
 *   sums     AvgPop, Generations, RepInstEffSum and TimePop, doubles in
 *            full precision; soup_out keeps them only with six decimals
 *            (%f), so a resumed run went on from rounded values (K3, found
 *            by gate GSR). Applied over the soup_out values. Version 2;
 *            a version 1 checkpoint has no sums section and is still read.
 *            Then AgeSum, int32, which soup_out does not hold at all: a
 *            run resumed after deaths in the current million printed a
 *            wrong AgeAvg ("aa") at the end of that million (K4, found by
 *            gate GSR in step E5 of docs/ecology-plan.md). Version 6; an
 *            older checkpoint reads AgeSum as 0, as before.
 *   world    only with world W on (world.c): "WRLD", a uint32 count of
 *            records, then per live cell with world state, in slot
 *            order: uint32 array, element, in[0..2], then uint8 next,
 *            outs, and uint32 done. Version 4.
 *   ecology  only with ecology E on (ecology.c): "ECOL", a uint32 length
 *            of the rest of the section, the colony and artifact serial
 *            counters, a uint32 count, then per live record with E state,
 *            in slot order, its kind and its colony or artifact data
 *            (docs/ecology-sketch.md, section 13). Version 5.
 *   RAM      only with RamSize (ecology.c, docs/ram-sketch.md): "RAMC",
 *            four uint64 counters (laid into RAM, left it, too large,
 *            instructions executed in it).
 *   agora    only with the agora (agora.c, docs/agora-sketch.md): "AGOR",
 *            its table, for analysis. Such a checkpoint is refused: a
 *            multi-soup run cannot be resumed.
 *   exp      only with an experiment active (experiment.c, X8): "EXPR",
 *            a uint32 count n, then n uint64: the work-unit counter, the
 *            experiment stream state and the use counters (ExpCount).
 *            Version 2 had no n and only the first two; version 3 had
 *            three counters, version 4 fourteen (counters missing from
 *            a file read as 0). Without an
 *            experiment the file ends after stats, as before, and a
 *            checkpoint is refused if its exp section does not match the
 *            opcode map.
 *
 * A V6.02 core_out has no header and is refused (D11).
 */

#include "license.h"
#include "tierra.h"
#include "globals.h"

#ifdef EXEINSTSIZTIMSLC
#error "the checkpoint does not save the EXEINSTSIZTIMSLC cell bits"
#endif /* EXEINSTSIZTIMSLC */

#define CK_MAGIC "TIERRACK"
#define CK_VERSION 7         /* 1: without the sums section;
                                2: experiment section without counters;
                                3: without the world section;
                                4: without the ecology section;
                                5: sums without AgeSum;
                                6: counters without nnx's sources */
#define CK_HEADER_LEN 48     /* magic 8, then 10 uint32 */

static FILE *ckf;            /* the open checkpoint */
static uint32_t ckversion;   /* version of the checkpoint being read */
static const char *ckname;   /* its name, for messages */

/* full-precision genotype statistics read by CheckpointRead, applied by
 * CheckpointStats */
typedef struct
{   int32_t size;
    int8_t label[4];
    double mpp;
    double mpi;
} CkStat;
static CkStat *ckstats;
static int32_t ckstatn;

[[noreturn]] static void ckfail(const char *what)
{   if (ckf)
    {   fclose(ckf);
        ckf = nullptr;
    }
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "Tierra checkpoint %s: %s", ckname, what);
    FEError(-1927, EXIT, NOWRITE, (char *)(&(Fbuf[0])));
    exit(1);    /* FEError does not return with EXIT */
}

/* ---- little-endian items ---- */

static void put_bytes(const void *p, size_t n)
{   if (n && fwrite(p, 1, n, ckf) != n)
        ckfail("write failed");
}

static void get_bytes(void *p, size_t n)
{   if (n && fread(p, 1, n, ckf) != n)
        ckfail("file is truncated");
}

static void put_u32(uint32_t v)
{   unsigned char b[4] = { (unsigned char)v, (unsigned char)(v >> 8),
        (unsigned char)(v >> 16), (unsigned char)(v >> 24) };
    put_bytes(b, 4);
}

static uint32_t get_u32(void)
{   unsigned char b[4];

    get_bytes(b, 4);
    return (uint32_t)b[0] | ((uint32_t)b[1] << 8) |
           ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
}

static void put_i32(int32_t v) { put_u32((uint32_t)v); }
static int32_t get_i32(void) { return (int32_t)get_u32(); }
static void put_i16(int16_t v) { put_u32((uint32_t)(int32_t)v); }
static int16_t get_i16(void) { return (int16_t)get_i32(); }
static void put_i8(int8_t v) { put_bytes(&v, 1); }
static int8_t get_i8(void) { int8_t v; get_bytes(&v, 1); return v; }
static void put_u8(uint8_t v) { put_bytes(&v, 1); }
static void put_u16(uint16_t v)
{   uint8_t b[2] = { (uint8_t)v, (uint8_t)(v >> 8) };

    put_bytes(b, 2);
}
static uint16_t get_u16(void)
{   uint8_t b[2];

    get_bytes(b, 2);
    return (uint16_t)(b[0] | b[1] << 8);
}
static uint8_t get_u8(void) { uint8_t v; get_bytes(&v, 1); return v; }

static void put_f64(double d)
{   uint64_t v;

    memcpy(&v, &d, sizeof(v));
    put_u32((uint32_t)v);
    put_u32((uint32_t)(v >> 32));
}

static double get_f64(void)
{   uint64_t v = get_u32();
    double d;

    v |= (uint64_t)get_u32() << 32;
    memcpy(&d, &v, sizeof(d));
    return d;
}

/* a present/absent flag for a pointer whose target follows */
static void put_u64(uint64_t v)
{   put_u32((uint32_t)v);
    put_u32((uint32_t)(v >> 32));
}

static uint64_t get_u64(void)
{   uint64_t lo = get_u32();

    return lo | ((uint64_t)get_u32() << 32);
}

static void put_flag(const void *p) { put_u8(p != nullptr); }
static bool get_flag(void) { return get_u8() != 0; }

/* ---- small structures ---- */

static void put_mem(const Mem *m) { put_i32(m->p); put_i32(m->s); }
static void get_mem(Mem *m) { m->p = get_i32(); m->s = get_i32(); }

static void put_cind(const CellInd *c) { put_u32(c->a); put_u32(c->i); }
static void get_cind(CellInd *c) { c->a = get_u32(); c->i = get_u32(); }

static void put_gtype(const Genotype *g)
{   put_i32(g->size);
    put_bytes(g->label, 4);
}

static void get_gtype(Genotype *g)
{   g->size = get_i32();
    get_bytes(g->label, 4);
}

static void put_metab(const Metabolism *m)
{   put_i32(m->inst); put_i32(m->instP); put_i32(m->flags);
    put_i32(m->mov_daught); put_i32(m->BreedTrue);
}

static void get_metab(Metabolism *m)
{   m->inst = get_i32(); m->instP = get_i32(); m->flags = get_i32();
    m->mov_daught = get_i32(); m->BreedTrue = get_i32();
}

/* Dem.genome points into the soup; it is saved as an offset. Anything
 * else (a dead cell's stale pointer) is saved as absent. */
static void put_genome_ptr(FpInst g)
{   if (g && soup && g >= soup && g < soup + SoupSize)
    {   put_u8(1);
        put_i32((int32_t)(g - soup));
    }
    else
        put_u8(0);
}

static FpInst get_genome_ptr(void)
{   int32_t off;

    if (!get_u8())
        return nullptr;
    off = get_i32();
    if (off < 0 || off >= SoupSize)
        ckfail("genome offset out of range");
    return soup + off;
}

static void put_dem(const Dem *d)
{   put_gtype(&d->gen);
    put_i32(d->RanID); put_i32(d->gi); put_i32(d->hash);
    put_mem(&d->mg);
    put_i32(d->fecundity); put_i32(d->sensattempt); put_i32(d->flags);
    put_i32(d->mov_daught); put_i32(d->MovOffMin); put_i32(d->MovOffMax);
    put_i32(d->inst); put_i32(d->repinst); put_i32(d->instP);
    put_i32(d->mut); put_i32(d->flaw); put_i32(d->max_cpus);
    put_metab(&d->d1);
    put_gtype(&d->parent);
    put_cind(&d->ne);
    put_i8(d->is); put_i8(d->dm); put_i8(d->ploidy);
    put_genome_ptr(d->genome);
    put_i32(d->origgi); put_i32(d->nonslfmut); put_i32(d->srctrksw);
    put_i32(d->thrdanacolldone); put_i32(d->birthtime);
}

static void get_dem(Dem *d)
{   get_gtype(&d->gen);
    d->RanID = get_i32(); d->gi = get_i32(); d->hash = get_i32();
    get_mem(&d->mg);
    d->fecundity = get_i32(); d->sensattempt = get_i32();
    d->flags = get_i32();
    d->mov_daught = get_i32(); d->MovOffMin = get_i32();
    d->MovOffMax = get_i32();
    d->inst = get_i32(); d->repinst = get_i32(); d->instP = get_i32();
    d->mut = get_i32(); d->flaw = get_i32(); d->max_cpus = get_i32();
    get_metab(&d->d1);
    get_gtype(&d->parent);
    get_cind(&d->ne);
    d->is = get_i8(); d->dm = get_i8(); d->ploidy = get_i8();
    d->genome = get_genome_ptr();
    d->origgi = get_i32(); d->nonslfmut = get_i32();
    d->srctrksw = get_i32();
    d->thrdanacolldone = get_i32(); d->birthtime = get_i32();
}

/* ---- CPU ---- */

static void put_cpu(const Cpu *c)
{   int32_t i;

    for (i = 0; i < ALOC_REG; i++)
        put_i32(c->re[i]);
    put_i32(c->ip);
    put_i32(c->sp);
    for (i = 0; i < STACK_SIZE; i++)
        put_i32(c->st[i]);
    put_u8((uint8_t)c->fl.E); put_u8((uint8_t)c->fl.S);
    put_u8((uint8_t)c->fl.Z); put_u8((uint8_t)c->fl.B);
    put_u8((uint8_t)c->fl.D);
    put_i8(c->cf.Se.i); put_i8(c->cf.Se.t);
    put_i8(c->cf.De.i); put_i8(c->cf.De.t);
    put_i8(c->cf.So.i); put_i8(c->cf.So.t);
    put_i32(c->sy.G); put_i8(c->sy.sync);
    put_i8(c->slicexit);
    put_i32(c->threadid); put_i32(c->parthrdid);
    put_i16(c->prvgene); put_i16(c->curgene);
    put_i32(c->prvcallins); put_i32(c->prvcalltcmpstr);
    put_i32(c->prvcalltcmplen);
    put_i32(c->callins); put_i32(c->calltcmpstr); put_i32(c->calltcmplen);
    put_i32(c->prvretins); put_i32(c->retins);
    put_i32(c->curcallvlcell); put_i32(c->curcallvlthrd);
    put_i32(c->cpu_crcalvlid);
    /* cpu_crcalvlint is found again from cpu_crcalvlid, as in V6.02 */
}

static void get_cpu(Cpu *c)
{   int32_t i;

    for (i = 0; i < ALOC_REG; i++)
        c->re[i] = get_i32();
    c->ip = get_i32();
    c->sp = get_i32();
    for (i = 0; i < STACK_SIZE; i++)
        c->st[i] = get_i32();
    c->fl.E = get_u8(); c->fl.S = get_u8(); c->fl.Z = get_u8();
    c->fl.B = get_u8(); c->fl.D = get_u8();
    c->cf.Se.i = get_i8(); c->cf.Se.t = get_i8();
    c->cf.De.i = get_i8(); c->cf.De.t = get_i8();
    c->cf.So.i = get_i8(); c->cf.So.t = get_i8();
    c->sy.G = get_i32(); c->sy.sync = get_i8();
    c->slicexit = get_i8();
    c->threadid = get_i32(); c->parthrdid = get_i32();
    c->prvgene = get_i16(); c->curgene = get_i16();
    c->prvcallins = get_i32(); c->prvcalltcmpstr = get_i32();
    c->prvcalltcmplen = get_i32();
    c->callins = get_i32(); c->calltcmpstr = get_i32();
    c->calltcmplen = get_i32();
    c->prvretins = get_i32(); c->retins = get_i32();
    c->curcallvlcell = get_i32(); c->curcallvlthrd = get_i32();
    c->cpu_crcalvlid = get_i32();
    c->cpu_crcalvlint = nullptr;
}

#ifdef IO
static void put_pgbf(const PGbf *p)
{   int32_t i;

    put_i32(p->pgbf_siz);
    put_flag(p->pgbf_buf);
    if (p->pgbf_buf)    /* siz values, then the read and write index */
        for (i = 0; i < p->pgbf_siz + 2; i++)
            put_i32(p->pgbf_buf[i]);
}

static void get_pgbf(PGbf *p)
{   int32_t i;

    p->pgbf_siz = get_i32();
    p->pgbf_buf = nullptr;
    if (get_flag())
    {   if (p->pgbf_siz < 0)
            ckfail("negative put/get buffer size");
        p->pgbf_buf = (Preg) tcalloc((uint32_t)p->pgbf_siz + 2,
            sizeof(Reg), 704);
        for (i = 0; i < p->pgbf_siz + 2; i++)
            p->pgbf_buf[i] = get_i32();
    }
}
#endif /* IO */

/* ---- cell ---- */

static void put_cell(const TCell *cp)
{   int32_t i;

    put_dem(&cp->d);
    put_cind(&cp->q.htis); put_cind(&cp->q.n_time); put_cind(&cp->q.p_time);
    put_cind(&cp->q.n_reap); put_cind(&cp->q.p_reap);
    put_cind(&cp->q.h_fecu); put_cind(&cp->q.l_fecu);
    put_mem(&cp->mm);
    put_mem(&cp->md);
    /* CpuA */
    put_i8(cp->c.sig.siz);
    put_flag(cp->c.sig.sig);
    if (cp->c.sig.sig)
        put_bytes(cp->c.sig.sig, (size_t)cp->c.sig.siz);
    put_i32(cp->c.ib);
    put_i32(cp->c.ac);
    put_i32(cp->c.n);
    put_flag(cp->c.ar);
    if (cp->c.ar)
        for (i = 0; i < cp->c.n; i++)
            put_cpu(&cp->c.ar[i]);
    /* the active CPU, as an index into ar */
    put_i32(cp->c.c && cp->c.ar ? (int32_t)(cp->c.c - cp->c.ar) : -1);
    put_i32(cp->c.sy.n);
    put_flag(cp->c.sy.sy);
    if (cp->c.sy.sy)
        for (i = 0; i < cp->c.sy.n; i++)
        {   put_i32(cp->c.sy.sy[i].ncpu);
            put_i32(cp->c.sy.sy[i].sync);
        }
    /* the current instruction definition, as an index into id */
    put_i32(cp->c.d ? (int32_t)(cp->c.d - id) : -1);
    put_i32(cp->c.io.siz);
    put_i32(cp->c.io.nio);
    put_flag(cp->c.io.io);
    if (cp->c.io.io)
        for (i = 0; i < cp->c.io.siz; i++)
        {   put_i32(cp->c.io.io[i].t);
            put_i32(cp->c.io.io[i].d.len);
            put_flag(cp->c.io.io[i].d.d);
            if (cp->c.io.io[i].d.d)
                put_bytes(cp->c.io.io[i].d.d, (size_t)cp->c.io.io[i].d.len);
        }
#ifdef IO
    put_pgbf(&cp->c.pg.pgb_put);
    put_pgbf(&cp->c.pg.pgb_get);
    put_i32(cp->c.gc.gb);
    put_i8(cp->c.gc.ty);
    put_i8(cp->c.gc.np);
#endif /* IO */
    put_i32(cp->c.threadct);
    put_i8(cp->ld);
}

static void get_cell(TCell *cp)
{   int32_t i;

    get_dem(&cp->d);
    get_cind(&cp->q.htis); get_cind(&cp->q.n_time); get_cind(&cp->q.p_time);
    get_cind(&cp->q.n_reap); get_cind(&cp->q.p_reap);
    get_cind(&cp->q.h_fecu); get_cind(&cp->q.l_fecu);
    get_mem(&cp->mm);
    get_mem(&cp->md);
    cp->c.sig.siz = get_i8();
    cp->c.sig.sig = nullptr;
    if (get_flag())
    {   if (cp->c.sig.siz < 0)
            ckfail("negative signal buffer size");
        cp->c.sig.sig = (int8_t *) tcalloc((uint32_t)cp->c.sig.siz,
            sizeof(int8_t), 706);
        get_bytes(cp->c.sig.sig, (size_t)cp->c.sig.siz);
    }
    cp->c.ib = get_i32();
    cp->c.ac = get_i32();
    cp->c.n = get_i32();
    cp->c.ar = nullptr;
    if (get_flag())
    {   if (cp->c.n < 0)
            ckfail("negative CPU count");
        cp->c.ar = (Cpu *) tcalloc((uint32_t)cp->c.n, sizeof(Cpu), 1902);
        for (i = 0; i < cp->c.n; i++)
            get_cpu(&cp->c.ar[i]);
    }
    i = get_i32();
    if (i >= 0 && (!cp->c.ar || i >= cp->c.n))
        ckfail("active CPU out of range");
    cp->c.c = i >= 0 ? &cp->c.ar[i] : nullptr;
    cp->c.sy.n = get_i32();
    cp->c.sy.sy = nullptr;
    if (get_flag())
    {   if (cp->c.sy.n < 0)
            ckfail("negative sync group count");
        cp->c.sy.sy = (Sync *) tcalloc((uint32_t)cp->c.sy.n, sizeof(Sync),
            707);
        for (i = 0; i < cp->c.sy.n; i++)
        {   cp->c.sy.sy[i].ncpu = get_i32();
            cp->c.sy.sy[i].sync = get_i32();
        }
    }
    i = get_i32();
    cp->c.d = i >= 0 ? id + i : nullptr;
    cp->c.io.siz = get_i32();
    cp->c.io.nio = get_i32();
    cp->c.io.io = nullptr;
    if (get_flag())
    {   if (cp->c.io.siz < 0)
            ckfail("negative IO buffer size");
        cp->c.io.io = (IOS *) tcalloc((uint32_t)cp->c.io.siz, sizeof(IOS),
            700);
        for (i = 0; i < cp->c.io.siz; i++)
        {   cp->c.io.io[i].t = get_i32();
            cp->c.io.io[i].d.len = get_i32();
            cp->c.io.io[i].d.d = nullptr;
            if (get_flag())
            {   if (cp->c.io.io[i].d.len < 0)
                    ckfail("negative IO message length");
                cp->c.io.io[i].d.d = (int8_t *) tcalloc(
                    (uint32_t)cp->c.io.io[i].d.len, sizeof(int8_t), 701);
                get_bytes(cp->c.io.io[i].d.d,
                    (size_t)cp->c.io.io[i].d.len);
            }
        }
    }
#ifdef IO
    get_pgbf(&cp->c.pg.pgb_put);
    get_pgbf(&cp->c.pg.pgb_get);
    cp->c.gc.gb = get_i32();
    cp->c.gc.ty = get_i8();
    cp->c.gc.np = get_i8();
#endif /* IO */
    cp->c.threadct = get_i32();
    cp->ld = get_i8();
}

/* ---- the decode state ---- */

/* The scalar fields of is. Its pointers (sreg, dreg, sins, dins, dcel,
 * eins, crcalvlint, and odem.genome) refer to the cells and the soup of
 * the instruction that was executed last, and are set again by the next
 * decode. V6.02 saved them as stale addresses; here they are null. */
static void put_is(void)
{   put_i32(is.sval); put_i8(is.stra); put_i32(is.dval); put_i8(is.dtra);
    put_i32(is.dmod); put_i32(is.dran);
    put_i32(is.sval2); put_i8(is.stra2); put_i32(is.dval2);
    put_i8(is.dtra2); put_i32(is.dmod2); put_i32(is.dran2);
    put_i32(is.sval3); put_i8(is.stra3); put_i32(is.dval3);
    put_i8(is.dtra3); put_i32(is.dmod3); put_i32(is.dran3);
    put_i32(is.sval4); put_i8(is.stra4); put_i32(is.dval4);
    put_i8(is.dtra4); put_i32(is.dmod4); put_i32(is.dran4);
    put_i8(is.mode); put_i8(is.mode2); put_i8(is.mode3); put_i8(is.expr);
    put_i32(is.oip); put_i32(is.cipofst); put_u8(is.hipofsttype);
    put_i32(is.hipofst); put_i32(is.oncpu); put_i32(is.oac);
    put_i32(is.othreadid);
    put_dem(&is.odem);
    put_mem(&is.ocellmem);
    put_i32(is.oextrk); put_u8(is.odstoffsettype); put_i32(is.odstoffset);
    put_u32(is.oi32a); put_u32(is.oport); put_u8(is.onodetype);
    put_i32(is.divide); put_i32(is.di); put_i32(is.pdi);
    put_i8(is.iip); put_i8(is.dib); put_i32(is.ts);
    put_i32(is.oipic1); put_i32(is.oipis1);
}

static void get_is(void)
{   memset(&is, 0, sizeof(is));
    is.sval = get_i32(); is.stra = get_i8(); is.dval = get_i32();
    is.dtra = get_i8(); is.dmod = get_i32(); is.dran = get_i32();
    is.sval2 = get_i32(); is.stra2 = get_i8(); is.dval2 = get_i32();
    is.dtra2 = get_i8(); is.dmod2 = get_i32(); is.dran2 = get_i32();
    is.sval3 = get_i32(); is.stra3 = get_i8(); is.dval3 = get_i32();
    is.dtra3 = get_i8(); is.dmod3 = get_i32(); is.dran3 = get_i32();
    is.sval4 = get_i32(); is.stra4 = get_i8(); is.dval4 = get_i32();
    is.dtra4 = get_i8(); is.dmod4 = get_i32(); is.dran4 = get_i32();
    is.mode = get_i8(); is.mode2 = get_i8(); is.mode3 = get_i8();
    is.expr = get_i8();
    is.oip = get_i32(); is.cipofst = get_i32(); is.hipofsttype = get_u8();
    is.hipofst = get_i32(); is.oncpu = get_i32(); is.oac = get_i32();
    is.othreadid = get_i32();
    get_dem(&is.odem);
    get_mem(&is.ocellmem);
    is.oextrk = get_i32(); is.odstoffsettype = get_u8();
    is.odstoffset = get_i32();
    is.oi32a = get_u32(); is.oport = (uint16_t)get_u32();
    is.onodetype = get_u8();
    is.divide = get_i32(); is.di = get_i32(); is.pdi = get_i32();
    is.iip = get_i8(); is.dib = get_i8(); is.ts = get_i32();
    is.oipic1 = get_i32(); is.oipis1 = get_i32();
}

/* ---- header ---- */

static void put_header(void)
{   put_bytes(CK_MAGIC, 8);
    put_u32(CK_VERSION);
    put_u32(CK_HEADER_LEN);
    put_u32((uint32_t)SoupSize);
    put_u32((uint32_t)NumCelAr);
    put_u32((uint32_t)CelArSiz);
    put_u32((uint32_t)MaxFreeBlocks);
    put_u32(ALOC_REG);
    put_u32(STACK_SIZE);
    put_u32(PLOIDY);
    put_u32(98);    /* TrandArray */
}

static void get_header(void)
{   char magic[8];
    uint32_t v;

    if (fread(magic, 1, 8, ckf) != 8 || memcmp(magic, CK_MAGIC, 8))
        ckfail("not a C23 checkpoint (a V6.02 core_out cannot be resumed,"
            " D11)");
    if ((v = get_u32()) < 1 || v > CK_VERSION)
        ckfail("unknown checkpoint version");
    ckversion = v;
    if (get_u32() != CK_HEADER_LEN)
        ckfail("unexpected header length");
    if (get_u32() != (uint32_t)SoupSize)
        ckfail("SoupSize differs from soup_out");
    if (get_u32() != (uint32_t)NumCelAr || get_u32() != (uint32_t)CelArSiz)
        ckfail("cell array sizes differ from soup_out");
    if (get_u32() != (uint32_t)MaxFreeBlocks)
        ckfail("MaxFreeBlocks differs from soup_out");
    if (get_u32() != ALOC_REG || get_u32() != STACK_SIZE ||
            get_u32() != PLOIDY)
        ckfail("written by a build with other registers, stack or ploidy");
    if (get_u32() != 98)
        ckfail("unexpected RNG size");
}

/* ---- genotype statistics (K2) ---- */

static void put_stats(void)
{   int32_t si, gi, n = 0;
    GList *g;

    for (si = 0; si < siz_sl; si++)
        if (sl && sl[si])
            for (gi = 0; gi < sl[si]->a_num; gi++)
                if (!TNULL((g = sl[si]->g[gi])))
                    n++;
    put_i32(n);
    for (si = 0; si < siz_sl; si++)
        if (sl && sl[si])
            for (gi = 0; gi < sl[si]->a_num; gi++)
                if (!TNULL((g = sl[si]->g[gi])))
                {   put_gtype(&g->gen);
                    put_f64(g->MaxPropPop);
                    put_f64(g->MaxPropInst);
                }
}

static void get_stats(void)
{   int32_t i;
    Genotype t;

    if (ckstats)
    {   tfree(ckstats, ckstatn * (int32_t)sizeof(CkStat), 1908);
        ckstats = nullptr;
    }
    ckstatn = get_i32();
    if (ckstatn < 0)
        ckfail("negative genotype count");
    if (ckstatn)
        ckstats = (CkStat *) tcalloc((uint32_t)ckstatn, sizeof(CkStat),
            1908);
    for (i = 0; i < ckstatn; i++)
    {   get_gtype(&t);
        ckstats[i].size = t.size;
        memcpy(ckstats[i].label, t.label, 4);
        ckstats[i].mpp = get_f64();
        ckstats[i].mpi = get_f64();
    }
}

/*
 * CheckpointStats - give the genotypes that ReadGeneBank loaded from the
 *                   genebank files their full-precision MaxPropPop and
 *                   MaxPropInst from the checkpoint (K2, D13)
 */
void CheckpointStats(void)
{   int32_t i, gi;
    GList *g;

    for (i = 0; i < ckstatn; i++)
    {   if (!sl || ckstats[i].size < 0 || ckstats[i].size >= siz_sl ||
                !sl[ckstats[i].size])
            continue;
        for (gi = 0; gi < sl[ckstats[i].size]->a_num; gi++)
            if (!TNULL((g = sl[ckstats[i].size]->g[gi])) &&
                    !memcmp(g->gen.label, ckstats[i].label, 3))
            {   g->MaxPropPop = ckstats[i].mpp;
                g->MaxPropInst = ckstats[i].mpi;
                break;
            }
    }
    if (ckstats)
    {   tfree(ckstats, ckstatn * (int32_t)sizeof(CkStat), 1908);
        ckstats = nullptr;
    }
    ckstatn = 0;
}

/* ---- the file ---- */

/*
 * CheckpointWrite - write core_out (called by SavDynMem)
 */
void CheckpointWrite(const char *name)
{   int32_t i, j, k;
    CellInd cind[3];

    /* An error before the state is loaded (a refused checkpoint, a bad
     * soup_out) can lead here through FEError(..., WRITE). There is
     * nothing to save then, and the file on disk must stay as it is. */
    if (!soup || !cells || !FreeMemry || !ce || !TopReap || !BottomReap)
        return;
    ckname = name;
    if (!(ckf = fopen(name, "wb")))
        ckfail("cannot be opened for writing");
    put_header();
    put_bytes(soup, (size_t)SoupSize);
    for (i = 0; i < 98; i++)
        put_f64(TrandArray[i]);
    put_i32(lo.time); put_i32(lo.mtime); put_i8(lo.bd);
    put_i32(lo.size); put_bytes(lo.label, 4);
    put_is();
    cind[0] = BottomReap->q.htis;
    cind[1] = TopReap->q.htis;
    cind[2] = ce->q.htis;
    for (k = 0; k < 3; k++)
        put_cind(&cind[k]);
    for (i = 0; i < NumCelAr; i++)
        for (j = 0; j < CelArSiz; j++)
        {   put_cell(&cells[i][j]);
            WriteThrdAnaDat(&(cells[i][j].cell_thrdanadat), ckf);
        }
    for (i = 0; i < MaxFreeBlocks; i++)
    {   put_i32(FreeMemry[i].l); put_i32(FreeMemry[i].r);
        put_i32(FreeMemry[i].p); put_i32(FreeMemry[i].s);
    }
    put_i32(tmpl.n);
    for (i = 0; i < tmpl.n; i++)
        put_i32(tmpl.l[i]);
    put_stats();
    put_f64(AvgPop); put_f64(Generations);
    put_f64(RepInstEffSum); put_f64(TimePop);
    put_i32(AgeSum);
    if (WorldOn)
    {   uint32_t n = 0;
        WCell *w;

        for (i = 0; i < NumCelAr; i++)
            for (j = 0; j < CelArSiz; j++)
                if (cells[i][j].ld && (w = WorldCell((uint32_t)i,
                    (uint32_t)j)) && w->used)
                    n++;
        put_bytes("WRLD", 4);
        put_u32(n);
        for (i = 0; i < NumCelAr; i++)
            for (j = 0; j < CelArSiz; j++)
                if (cells[i][j].ld && (w = WorldCell((uint32_t)i,
                    (uint32_t)j)) && w->used)
                {   put_u32((uint32_t)i); put_u32((uint32_t)j);
                    for (k = 0; k < 3; k++)
                        put_u32(w->in[k]);
                    put_u8(w->next); put_u8(w->outs); put_u32(w->done);
                }
        if (WorldInflow)    /* task pools (world.c, ED38) */
            WorldPoolWrite(put_u16, put_u32, put_u64, put_bytes);
    }
    if (EcoOn)    /* ecology.c */
        EcoCheckpointWrite(put_u8, put_u16, put_u32, put_u64, put_bytes);
    if (EcoOn && RamSize)    /* ecology.c (A7) */
        EcoRamWrite(put_u64, put_bytes);
    if (AgoraOn)    /* agora.c */
        AgoraCheckpointWrite(put_u32, put_u64, put_bytes);
    if (ExpOn)
    {   put_bytes("EXPR", 4);
        put_u32(2 + EXP_NCOUNT);
        put_u64(ExpWork);
        put_u64(ExpStreamState());
        for (i = 0; i < EXP_NCOUNT; i++)
            put_u64(ExpCount[i]);
    }
    if (fclose(ckf))
        ckfail("write failed");
    ckf = nullptr;
}

/*
 * memcheck - every soup slot of the checkpoint is in exactly one block:
 *            a free block of the allocator's tree, or the memory or
 *            daughter block of a live cell record (artifacts included).
 *            A slot in none is lost memory (step E7: mal once gave a
 *            block to a dead cell), a slot in two a double owner. RAM's
 *            free slots (step A7) are in none.
 */
static void memcheck(void)
{   uint8_t *own = (uint8_t *) calloc((size_t)SoupSize, 1);
    int32_t *stack = (int32_t *) malloc((size_t)MaxFreeBlocks *
        sizeof *stack);
    int32_t i, j, n = 0, k, a;
    const Mem *b[2];

    if (!own || !stack)
        ckfail("out of memory for the memory check");
    if (FreeMemry[0].r > 0 && FreeMemry[0].r < MaxFreeBlocks)
        stack[n++] = FreeMemry[0].r;
    while (n)
    {   k = stack[--n];
        for (a = 0; a < FreeMemry[k].s; a++)
            if (own[ad(FreeMemry[k].p + a)]++)
                ckfail("a soup slot is free twice");
        if (FreeMemry[k].l > 0 && FreeMemry[k].l < MaxFreeBlocks &&
            n < MaxFreeBlocks)
            stack[n++] = FreeMemry[k].l;
        if (FreeMemry[k].r > 0 && FreeMemry[k].r < MaxFreeBlocks &&
            n < MaxFreeBlocks)
            stack[n++] = FreeMemry[k].r;
    }
    for (i = 0; i < NumCelAr; i++)
        for (j = 0; j < CelArSiz; j++)
            if (cells[i][j].ld && (i || j >= 2))
            {   b[0] = &cells[i][j].mm;
                b[1] = &cells[i][j].md;
                for (k = 0; k < 2; k++)
                    for (a = 0; a < b[k]->s; a++)
                        if (own[ad(b[k]->p + a)]++)
                            ckfail("a soup slot is owned twice");
            }
    for (a = 0; a < SoupSize; a++)
        if (!own[a] && !EcoRamIn(a))    /* RAM's free slots are not the
                                           tree's (A7) */
            ckfail("a soup slot is neither free nor a cell's (lost "
                "memory)");
    free(stack);
    free(own);
}

/*
 * CheckpointRead - read core_out (called by ReadDynMem): allocate the
 *                  soup, the cells and the free-memory nodes and fill them
 */
void CheckpointRead(const char *name)
{   int32_t i, j, k, l;
    CellInd cind[3];
    TCell *cr;
    CalLvlIntByIDArr calvlintrvlkupid;

    ckname = name;
    if (!(ckf = fopen(name, "rb")))
        ckfail("cannot be opened for reading");
    get_header();
    soup = (HpInst) thcalloc((uint32_t) SoupSize, sizeof(Instruction), 1906);
    get_bytes(soup, (size_t)SoupSize);
    for (i = 0; i < 98; i++)
        TrandArray[i] = get_f64();
    lo.time = get_i32(); lo.mtime = get_i32(); lo.bd = get_i8();
    lo.size = get_i32(); get_bytes(lo.label, 4);
    get_is();
    for (k = 0; k < 3; k++)
        get_cind(&cind[k]);
    for (k = 0; k < 3; k++)
        if (cind[k].a >= (uint32_t)NumCelAr || cind[k].i >= (uint32_t)CelArSiz)
            ckfail("queue index out of range");
    cells = (Pcells *) tcalloc(NumCelAr, sizeof(Pcells), 1900);
    for (i = 0; i < NumCelAr; i++)
    {   cells[i] = (Pcells) tcalloc(CelArSiz, sizeof(TCell), 1901);
        for (j = 0; j < CelArSiz; j++)
        {   cr = &cells[i][j];
            get_cell(cr);
            ReadThrdAnaDat(&(cr->cell_thrdanadat), &calvlintrvlkupid, ckf);
            if (cr->cell_thrdanadat.mtad_rtcalvlint)
            {   for (l = 0; l < cr->c.n; l++)
                    cr->c.ar[l].cpu_crcalvlint =
                        calvlintrvlkupid.clid_array[
                        cr->c.ar[l].cpu_crcalvlid];
                FreeDynArr((DynArr *)(&calvlintrvlkupid), 2219, 0);
            }
        }
    }
    FreeMemry = (MemFr Fp) tcalloc(MaxFreeBlocks, sizeof(MemFr), 1907);
    for (i = 0; i < MaxFreeBlocks; i++)
    {   FreeMemry[i].l = get_i32(); FreeMemry[i].r = get_i32();
        FreeMemry[i].p = get_i32(); FreeMemry[i].s = get_i32();
    }
    tmpl.n = get_i32();
    tmpl.l = nullptr;
    if (tmpl.n < 0)
        ckfail("negative .tmp list size");
    if (tmpl.n)
    {   tmpl.l = (int32_t *) tcalloc(tmpl.n, sizeof(int32_t), 1406);
        for (i = 0; i < tmpl.n; i++)
            tmpl.l[i] = get_i32();
    }
    get_stats();
    if (ckversion >= 2)
    {   AvgPop = get_f64(); Generations = get_f64();
        RepInstEffSum = get_f64(); TimePop = get_f64();
    }
    if (ckversion >= 6)
        AgeSum = get_i32();
    if (WorldOn)
    {   char tag[4];
        uint32_t n, a, e;
        WCell *w;

        if (ckversion < 4 || fread(tag, 1, 4, ckf) != 4 ||
            memcmp(tag, "WRLD", 4))
            ckfail("no world state, but the opcode map names inp or out");
        n = get_u32();
        for (; n; n--)
        {   a = get_u32(); e = get_u32();
            if (a >= (uint32_t)NumCelAr || e >= (uint32_t)CelArSiz ||
                !cells[a][e].ld)
                ckfail("world state for a slot without a live cell");
            w = WorldCellNew(a, e);
            for (k = 0; k < 3; k++)
                w->in[k] = get_u32();
            w->next = get_u8(); w->outs = get_u8();
            w->done = (uint16_t)get_u32();
            w->used = 1;
        }
        if (WorldInflow)
        {   if (fread(tag, 1, 4, ckf) != 4 || memcmp(tag, "WPOL", 4))
                ckfail("no task pools, but WorldInflow is on");
            WorldPoolRead(get_u16, get_u32, get_u64, ckfail);
        }
        else
        {   size_t got = fread(tag, 1, 4, ckf);

            if (got == 4 && !memcmp(tag, "WPOL", 4))
                ckfail("task pools, but WorldInflow is 0");
            if (got && fseek(ckf, -(long)got, SEEK_CUR))
                ckfail("seek failed");
        }
    }
    if (EcoOn)
    {   char tag[4];

        if (ckversion < 5 || fread(tag, 1, 4, ckf) != 4 ||
            memcmp(tag, "ECOL", 4))
            ckfail("no ecology state, but the opcode map names divc, lay,"
                " take or try");
        EcoCheckpointRead(get_u8, get_u16, get_u32, get_u64, get_bytes,
            ckfail);
        if (RamSize)
        {   if (fread(tag, 1, 4, ckf) != 4 || memcmp(tag, "RAMC", 4))
                ckfail("no RAM section, but RamSize is set");
            EcoRamRead(get_u64);
        }
        {   size_t got = fread(tag, 1, 4, ckf);

            if (got == 4 && !memcmp(tag, "RAMC", 4))
                ckfail("a RAM section, but RamSize is 0");
            if (got == 4 && !memcmp(tag, "AGOR", 4))
                ckfail("the agora: a multi-soup run cannot be resumed");
            if (got && fseek(ckf, -(long)got, SEEK_CUR))
                ckfail("seek failed");
        }
    }
    if (ExpOn)
    {   char tag[4];
        uint64_t work;
        uint32_t n = 2 + 3;     /* version 3 */

        if (fread(tag, 1, 4, ckf) != 4 || memcmp(tag, "EXPR", 4))
            ckfail("no experiment state, but the opcode map names an"
                " experiment instruction");
        if (ckversion >= 3 && ((n = get_u32()) < 2 ||
            n > 2 + EXP_NCOUNT || (ckversion == 4 && n != 2 + 14) ||
            ((ckversion == 5 || ckversion == 6) && n != 2 + EXP_NCOUNT6) ||
            (ckversion >= 7 && n != 2 + EXP_NCOUNT)))
            ckfail("unexpected size of the experiment section");
        work = get_u64();
        ExpSetState(work, get_u64());
        for (i = 0; i < EXP_NCOUNT; i++)
            ExpCount[i] = ckversion >= 3 && (uint32_t)i < n - 2 ?
                get_u64() : 0;
    }
    if (fgetc(ckf) != EOF)
        ckfail(ExpOn ? "unexpected data after the end" :
            "unexpected data after the end (experiment state, but the"
            " opcode map names no experiment instruction?)");
    fclose(ckf);
    ckf = nullptr;

    TopDummy = &cells[0][0];
    BottomDummy = &cells[0][1];
    BottomReap = &cells[cind[0].a][cind[0].i];
    TopReap = &cells[cind[1].a][cind[1].i];
    ce = &cells[cind[2].a][cind[2].i];
    EcoCheckpointCheck(ckfail);     /* ecology E: the colonies' queues */
    memcheck();                     /* every slot free or a cell's */
    HostMapRebuild();    /* hostmap.c (Phase 3b) */
}
