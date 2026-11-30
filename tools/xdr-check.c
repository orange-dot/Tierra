/* xdr-check.c - test program of tools/xdr-check (Phase 2c, gate G2)
 *
 * Compiled twice by tools/xdr-check: with -DXDRCHECK_REF against libtirpc
 * and the rpcgen output of the last tree that used them, and without it
 * against tierra/xdr_codec.c. Both builds must print the same bytes.
 *
 *   xdr-check vectors        every structure and item: encode random
 *                            values, encode into buffers that are too
 *                            small, decode random bytes (also too few),
 *                            in place and into a null array
 *   xdr-check synth FILE     write a genebank archive with random values
 *                            and thread analysis data in every genotype
 *                            (no run writes such data: thread analysis
 *                            crashes in V6.02, see CHANGES.md)
 *   xdr-check walk FILE...   decode a genebank archive (.gen) completely,
 *                            item by item, encode every item again at its
 *                            offset, and compare with the file
 *
 * Output is text: the status, position and bytes of every call, and the
 * memory of every decoded structure. So a difference in decoding shows up
 * even when encoding the decoded value gives the original bytes back.
 *
 * Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
 * all of it, under the terms of the Tierra license in tierra/license.h.
 */

#include <stdint.h>

#ifdef XDRCHECK_REF
#include <rpc/rpc.h>
#include "genebank.h"
#include "port_xdr.h"
#else
#include "xdr_codec.h"
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef PLOIDY
#define PLOIDY 1
#endif

/* ---- output helpers ---- */

static void hex(const char *tag, const void *p, size_t n)
{   const unsigned char *b = p;
    size_t i;

    printf("%s %lu ", tag, (unsigned long)n);
    for (i = 0; i < n; i++)
        printf("%02x", b[i]);
    putchar('\n');
}

/* xorshift64*, fixed seed: the same values in both builds */
static unsigned long long rng = 0x9e3779b97f4a7c15ULL;
static unsigned int rnd(void)
{   rng ^= rng >> 12; rng ^= rng << 25; rng ^= rng >> 27;
    return (unsigned int)((rng * 2685821657736338717ULL) >> 32);
}
static void fill(void *p, size_t n)
{   unsigned char *b = p;
    while (n--)
        *b++ = (unsigned char)rnd();
}

/* ---- vectors ---- */

#define BUF 8192
static unsigned char enc[BUF], src[BUF];

typedef bool_t (*proc)(XDR *, void *);

/* One structure type without arrays: N random values. */
static void plain(const char *name, proc f, size_t size, int count)
{   XDR x;
    int k;
    u_int pos, cut;
    bool_t ok;
    void *obj = malloc(size), *dec = malloc(size);

    for (k = 0; k < count; k++)
    {   printf("%s %d\n", name, k);
        fill(obj, size);
        /* encode, full buffer */
        memset(enc, 0xaa, BUF);
        xdrmem_create(&x, (char *)enc, BUF, XDR_ENCODE);
        ok = f(&x, obj);
        pos = xdr_getpos(&x);
        printf("enc %d %u\n", ok, pos);
        hex("bytes", enc, pos);
        /* encode, buffer too small */
        cut = pos ? rnd() % pos : 0;
        memset(enc, 0xaa, BUF);
        xdrmem_create(&x, (char *)enc, cut, XDR_ENCODE);
        ok = f(&x, obj);
        printf("enc-cut %u %d %u\n", cut, ok, xdr_getpos(&x));
        hex("bytes", enc, cut + 4);
        /* decode random bytes, enough and too few */
        fill(src, pos + 8);
        memset(dec, 0x55, size);
        xdrmem_create(&x, (char *)src, pos + 8, XDR_DECODE);
        ok = f(&x, dec);
        printf("dec %d %u\n", ok, xdr_getpos(&x));
        hex("mem", dec, size);
        cut = pos ? rnd() % pos : 0;
        memset(dec, 0x55, size);
        xdrmem_create(&x, (char *)src, cut, XDR_DECODE);
        ok = f(&x, dec);
        printf("dec-cut %u %d %u\n", cut, ok, xdr_getpos(&x));
        hex("mem", dec, size);
    }
    free(obj);
    free(dec);
}

/* Counted arrays: GBGenome, GBGenBits (xdrwrd) and GBindx_t (indx_t).
 * The three structures have the same shape: a count and a pointer. */
struct arr { u_int len; char *val; };

static void counted(const char *name, proc f, size_t elsize, int count)
{   XDR x;
    int k, mode;
    u_int pos, cut, n, cap = 64;
    bool_t ok;
    struct arr a, d;
    char *store = malloc(cap * elsize), *buf = malloc(cap * elsize);

    for (k = 0; k < count; k++)
    {   printf("%s %d\n", name, k);
        n = rnd() % 13;
        fill(store, n * elsize);
        a.len = n;
        a.val = store;
        memset(enc, 0xaa, BUF);
        xdrmem_create(&x, (char *)enc, BUF, XDR_ENCODE);
        ok = f(&x, &a);
        pos = xdr_getpos(&x);
        printf("enc %d %u\n", ok, pos);
        hex("bytes", enc, pos);
        cut = rnd() % pos;
        memset(enc, 0xaa, BUF);
        xdrmem_create(&x, (char *)enc, cut, XDR_ENCODE);
        ok = f(&x, &a);
        printf("enc-cut %u %d %u\n", cut, ok, xdr_getpos(&x));
        hex("bytes", enc, cut + 4);
        /* decode: a count that fits in place, then random elements;
         * mode 0 in place, mode 1 into a null pointer (allocated) */
        for (mode = 0; mode < 2; mode++)
        {   n = rnd() % 13;
            fill(src, BUF);
            src[0] = src[1] = src[2] = 0;
            src[3] = (unsigned char)n;
            cut = (mode && (rnd() & 1)) ? rnd() % (4 + n * 80) : BUF;
            memset(buf, 0x55, cap * elsize);
            d.len = 0x5555;
            d.val = mode ? NULL : buf;
            xdrmem_create(&x, (char *)src, cut, XDR_DECODE);
            ok = f(&x, &d);
            printf("dec%d %u %d %u len %u null %d\n", mode, cut, ok,
                xdr_getpos(&x), d.len, d.val == NULL);
            if (d.val)
                hex("mem", d.val, (d.len < cap ? d.len : cap) * elsize);
            if (mode && d.val)
                free(d.val);
        }
    }
    /* a count that overflows count * element size: refused, nothing
     * allocated */
    memset(src, 0xff, 8);
    d.len = 0;
    d.val = NULL;
    xdrmem_create(&x, (char *)src, BUF, XDR_DECODE);
    ok = f(&x, &d);
    printf("dec-huge %d %u len %u null %d\n", ok, xdr_getpos(&x), d.len,
        d.val == NULL);
    free(store);
    free(buf);
}

#define PLAIN(T) plain(#T, (proc)xdr_##T, sizeof(T), 300)

static void vectors(void)
{   printf("sizeof head_t %lu indx_t %lu FilThrdAnaDat %lu ThrdAnaEvent %lu "
        "SoupUpdEvent %lu XDR %lu\n",
        (unsigned long)sizeof(head_t), (unsigned long)sizeof(indx_t),
        (unsigned long)sizeof(FilThrdAnaDat),
        (unsigned long)sizeof(ThrdAnaEvent),
        (unsigned long)sizeof(SoupUpdEvent), (unsigned long)sizeof(XDR));
    plain("int8_t", (proc)xdr_I8s, sizeof(int8_t), 300);
    plain("uint8_t", (proc)xdr_I8u, sizeof(uint8_t), 300);
    plain("int32_t", (proc)xdr_I32s, sizeof(int32_t), 300);
    plain("uint32_t", (proc)xdr_I32u, sizeof(uint32_t), 300);
    plain("uint32_t", (proc)xdr_N32u, sizeof(uint32_t), 300);
    plain("double", (proc)xdr_double, sizeof(double), 1000);
    PLAIN(DynArrCtrl);
    PLAIN(Mem);
    PLAIN(Event);
    PLAIN(head_t);
    PLAIN(Metabolism);
    PLAIN(indx_t);
    PLAIN(BaseThrdAnaDat);
    PLAIN(FilThrdAnaDat);
    PLAIN(BaseCallLvlIntrv);
    PLAIN(BasThreadDat);
    PLAIN(IdxThreadDat);
    PLAIN(ThrdAnaEvent);
    PLAIN(SoupUpdEvent);
    PLAIN(BasGenThrdDat);
    PLAIN(FilGenThrdDat);
    PLAIN(BasInstrThrd);
    PLAIN(FilInstrThrd);
    counted("GBGenome", (proc)xdr_GBGenome, sizeof(xdrwrd), 300);
    counted("GBGenBits", (proc)xdr_GBGenBits, sizeof(xdrwrd), 300);
    counted("GBindx_t", (proc)xdr_GBindx_t, sizeof(indx_t), 300);
}

/* ---- walk ---- */

static unsigned char *file, *back, *seen;
static long flen;
static long items, failures;

/* Decode one item at *off, print its memory, encode it again at the same
 * offset of back[], mark the bytes, and advance *off. */
static int item(const char *name, proc f, void *obj, size_t size, long *off)
{   XDR x;
    u_int n;
    long i;

    memset(obj, 0, size);
    xdrmem_create(&x, (char *)file + *off, (u_int)(flen - *off), XDR_DECODE);
    if (!f(&x, obj))
    {   printf("decode failed: %s at %ld\n", name, *off);
        failures++;
        return 0;
    }
    n = xdr_getpos(&x);
    xdrmem_create(&x, (char *)back + *off, n, XDR_ENCODE);
    if (!f(&x, obj) || xdr_getpos(&x) != n)
    {   printf("encode failed: %s at %ld\n", name, *off);
        failures++;
        return 0;
    }
    for (i = 0; i < n; i++)
    {   if (seen[*off + i])
        {   printf("overlap: %s at %ld\n", name, *off + i);
            failures++;
        }
        seen[*off + i] = 1;
    }
    printf("%s %ld %u ", name, *off, n);
    hex("mem", obj, size);
    *off += n;
    items++;
    return 1;
}

static u_int pec(proc f, size_t size)
{   XDR x;
    void *z = calloc(1, size);

    xdrmem_create(&x, (char *)enc, BUF, XDR_ENCODE);
    f(&x, z);
    free(z);
    return xdr_getpos(&x);
}

static int calltree(long *off)
{   BaseCallLvlIntrv c;
    int32_t i, n;

    if (!item("BaseCallLvlIntrv", (proc)xdr_BaseCallLvlIntrv, &c,
            sizeof(c), off))
        return 0;
    n = c.clb_subintrvcnt;
    for (i = 0; i < n; i++)
        if (!calltree(off))
            return 0;
    return 1;
}

static int segbti(int32_t count, long *off)
{   FilGenThrdDat g;
    FilInstrThrd t;
    int32_t i, j, k, l, n, m, id;

    for (i = 0; i < count; i++)
        for (k = 0; k < PLOIDY; k++)
        {   if (!item("FilGenThrdDat", (proc)xdr_FilGenThrdDat, &g,
                    sizeof(g), off))
                return 0;
            n = g.xgdt_thrd_ara_ctrl.dync_elmused;
            for (j = 0; j < n; j++)
            {   if (!item("FilInstrThrd", (proc)xdr_FilInstrThrd, &t,
                        sizeof(t), off))
                    return 0;
                m = t.fith_calvlint_ctrl.dync_elmused;
                for (l = 0; l < m; l++)
                    if (!item("int32_t", (proc)xdr_I32s, &id, sizeof(id), off))
                        return 0;
            }
        }
    return 1;
}

static void walk(const char *name)
{   FILE *fp;
    head_t h;
    GBindx_t ix;
    GBGenome gg;
    GBGenBits gb;
    FilThrdAnaDat fa;
    IdxThreadDat it;
    ThrdAnaEvent te;
    SoupUpdEvent se;
    long off, start, end, i, j, uncovered = 0, diff = -1;
    u_int p_head, p_indx, p_bcli, p_itd, p_tae, p_sue, p_fgtd, p_fit;
    long tasize;

    p_head = pec((proc)xdr_head_t, sizeof(head_t));
    p_indx = pec((proc)xdr_indx_t, sizeof(indx_t));
    p_bcli = pec((proc)xdr_BaseCallLvlIntrv, sizeof(BaseCallLvlIntrv));
    p_itd = pec((proc)xdr_IdxThreadDat, sizeof(IdxThreadDat));
    p_tae = pec((proc)xdr_ThrdAnaEvent, sizeof(ThrdAnaEvent));
    p_sue = pec((proc)xdr_SoupUpdEvent, sizeof(SoupUpdEvent));
    p_fgtd = pec((proc)xdr_FilGenThrdDat, sizeof(FilGenThrdDat));
    p_fit = pec((proc)xdr_FilInstrThrd, sizeof(FilInstrThrd));

    items = failures = 0;
    if (!(fp = fopen(name, "rb")))
    {   printf("%s: cannot open\n", name);
        failures++;
        return;
    }
    fseek(fp, 0, SEEK_END);
    flen = ftell(fp);
    rewind(fp);
    file = malloc(flen + 1);
    back = calloc(1, flen + 1);
    seen = calloc(1, flen + 1);
    if (fread(file, 1, flen, fp) != (size_t)flen)
        failures++;
    fclose(fp);
    printf("file %s %ld\n", name, flen);

    off = 0;
    if (!item("head_t", (proc)xdr_head_t, &h, sizeof(h), &off))
        goto done;
    if (off != p_head)
        printf("head size %ld\n", off), failures++;
    memset(&ix, 0, sizeof(ix));
    /* the index: a GBindx_t of n_alloc entries */
    {   XDR x;
        u_int n;
        xdrmem_create(&x, (char *)file + off, (u_int)(flen - off), XDR_DECODE);
        if (!xdr_GBindx_t(&x, &ix))
        {   printf("decode failed: GBindx_t at %ld\n", off);
            failures++;
            goto done;
        }
        n = xdr_getpos(&x);
        xdrmem_create(&x, (char *)back + off, n, XDR_ENCODE);
        if (!xdr_GBindx_t(&x, &ix) || xdr_getpos(&x) != n)
        {   printf("encode failed: GBindx_t\n");
            failures++;
            goto done;
        }
        memset(seen + off, 1, n);
        printf("GBindx_t %ld %u len %u n %d n_alloc %d\n", off, n,
            ix.array.array_len, h.n, h.n_alloc);
        if (ix.array.array_val)
            hex("mem", ix.array.array_val,
                ix.array.array_len * sizeof(indx_t));
        if (ix.array.array_len != (u_int)h.n_alloc ||
                n != 4 + h.n_alloc * p_indx)
            printf("index size mismatch\n"), failures++;
        off += n;
        items++;
    }
    /* the genotypes */
    for (i = 0; i < h.n; i++)
    {   start = off = ix.array.array_val[i].g_off;
        printf("genotype %ld %.3s at %ld\n", i,
            (char *)ix.array.array_val[i].gen, off);
        memset(&gg, 0, sizeof(gg));
        memset(&gb, 0, sizeof(gb));
        /* GBGenome and GBGenBits allocate on decode */
        {   XDR x;
            u_int n;
            xdrmem_create(&x, (char *)file + off, (u_int)(flen - off),
                XDR_DECODE);
            if (!xdr_GBGenome(&x, &gg) || !xdr_GBGenBits(&x, &gb))
            {   printf("decode failed: genome at %ld\n", off);
                failures++;
                goto done;
            }
            n = xdr_getpos(&x);
            xdrmem_create(&x, (char *)back + off, n, XDR_ENCODE);
            if (!xdr_GBGenome(&x, &gg) || !xdr_GBGenBits(&x, &gb) ||
                    xdr_getpos(&x) != n)
            {   printf("encode failed: genome\n");
                failures++;
                goto done;
            }
            for (j = 0; j < n; j++)
                seen[off + j]++;
            printf("genome %u genbits %u\n", gg.array.array_len,
                gb.array.array_len);
            hex("mem", gg.array.array_val, gg.array.array_len * 4);
            hex("mem", gb.array.array_val, gb.array.array_len * 4);
            free(gg.array.array_val);
            free(gb.array.array_val);
            off += n;
            items += 2;
        }
        if (!item("FilThrdAnaDat", (proc)xdr_FilThrdAnaDat, &fa,
                sizeof(fa), &off))
            goto done;
        tasize = fa.ftad_base.btad_callvlintcnt * p_bcli +
            fa.ftad_thdatara_ctrl.dync_elmused * p_itd +
            fa.ftad_event_ctrl.dync_elmused * p_tae +
            fa.ftad_soupupdevt_ctrl.dync_elmused * p_sue +
            (fa.ftad_cpysegbti_ctrl.dync_elmused +
             fa.ftad_codsegbti_ctrl.dync_elmused) * p_fgtd * PLOIDY +
            fa.ftad_base.btad_FilInstrThrd_ct * p_fit +
            fa.ftad_base.btad_CalLvlIntByID_ct * 4;
        end = off + tasize;
        if (tasize)
        {   if (fa.ftad_rtcalvlint >= 0 && !calltree(&off))
                goto done;
            for (j = 0; j < fa.ftad_thdatara_ctrl.dync_elmused; j++)
                if (!item("IdxThreadDat", (proc)xdr_IdxThreadDat, &it,
                        sizeof(it), &off))
                    goto done;
            for (j = 0; j < fa.ftad_event_ctrl.dync_elmused; j++)
                if (!item("ThrdAnaEvent", (proc)xdr_ThrdAnaEvent, &te,
                        sizeof(te), &off))
                    goto done;
            for (j = 0; j < fa.ftad_soupupdevt_ctrl.dync_elmused; j++)
                if (!item("SoupUpdEvent", (proc)xdr_SoupUpdEvent, &se,
                        sizeof(se), &off))
                    goto done;
            if (!segbti(fa.ftad_cpysegbti_ctrl.dync_elmused, &off) ||
                    !segbti(fa.ftad_codsegbti_ctrl.dync_elmused, &off))
                goto done;
        }
        if (off != end)
        {   printf("thread data: %ld bytes decoded, %ld expected\n",
                off - (end - tasize), tasize);
            failures++;
        }
        printf("genotype end %ld (%ld bytes)\n", off, off - start);
    }

done:
    for (i = 0; i < flen; i++)
        if (!seen[i])
        {   uncovered++;
            back[i] = file[i];
        }
        else if (diff < 0 && back[i] != file[i])
            diff = i;
    printf("items %ld uncovered %ld failures %ld\n", items, uncovered,
        failures);
    if (diff >= 0 || failures)
        printf("ROUNDTRIP FAILED, first difference at %ld\n", diff);
    else
        printf("ROUNDTRIP OK\n");
    free(ix.array.array_val);
    free(file);
    free(back);
    free(seen);
}

/* ---- synth ---- */

static XDR sx;
static int32_t nodes, instrs, ids;

static void put(proc f, void *obj)
{   if (!f(&sx, obj))
    {   fprintf(stderr, "synth: buffer full\n");
        exit(1);
    }
}

static void synthtree(int depth)
{   BaseCallLvlIntrv c;
    int32_t i;

    fill(&c, sizeof(c));
    c.clb_subintrvcnt = depth < 3 ? (int32_t)(rnd() % 3) : 0;
    put((proc)xdr_BaseCallLvlIntrv, &c);
    nodes++;
    for (i = 0; i < c.clb_subintrvcnt; i++)
        synthtree(depth + 1);
}

static void synthseg(int32_t count)
{   FilGenThrdDat g;
    FilInstrThrd t;
    int32_t i, j, k, l, id;

    for (i = 0; i < count; i++)
        for (k = 0; k < PLOIDY; k++)
        {   fill(&g, sizeof(g));
            g.xgdt_thrd_ara_ctrl.dync_elmused = (int32_t)(rnd() % 4);
            put((proc)xdr_FilGenThrdDat, &g);
            for (j = 0; j < g.xgdt_thrd_ara_ctrl.dync_elmused; j++)
            {   fill(&t, sizeof(t));
                t.fith_calvlint_ctrl.dync_elmused = (int32_t)(rnd() % 4);
                put((proc)xdr_FilInstrThrd, &t);
                instrs++;
                for (l = 0; l < t.fith_calvlint_ctrl.dync_elmused; l++)
                {   id = (int32_t)rnd();
                    put((proc)xdr_I32s, &id);
                    ids++;
                }
            }
        }
}

/* An archive of 12 genotypes of size 80, 5 spare index slots. Thread data
 * is written into a scratch stream first, so that the counts in
 * FilThrdAnaDat, which come before it, are known. */
static void synth(const char *name)
{   static unsigned char out[1 << 20], tbuf[1 << 18];
    head_t h;
    indx_t ix[17];
    GBindx_t gi;
    GBGenome gg;
    GBGenBits gb;
    FilThrdAnaDat fa;
    IdxThreadDat it;
    ThrdAnaEvent te;
    SoupUpdEvent se;
    xdrwrd words[40];
    FILE *fp;
    int32_t i, j, nev[3], seg[2];
    u_int p_head, p_indx, tlen;
    long off;

    p_head = pec((proc)xdr_head_t, sizeof(head_t));
    p_indx = pec((proc)xdr_indx_t, sizeof(indx_t));
    fill(&h, sizeof(h));
    h.size = 80;
    h.n = 12;
    h.n_alloc = 17;
    fill(ix, sizeof(ix));
    off = p_head + 4 + h.n_alloc * p_indx;
    for (i = 0; i < h.n; i++)
    {   ix[i].gen[0] = (int8_t)('a' + i);
        ix[i].gen[1] = 'a';
        ix[i].gen[2] = 'a';
        ix[i].gen[3] = 0;
        ix[i].g_off = (int32_t)off;
        xdrmem_create(&sx, (char *)out + off, sizeof(out) - off, XDR_ENCODE);
        fill(words, sizeof(words));
        gg.array.array_len = 20;
        gg.array.array_val = words;
        gb.array.array_len = 20;
        gb.array.array_val = words + 20;
        put((proc)xdr_GBGenome, &gg);
        put((proc)xdr_GBGenBits, &gb);
        /* thread data into tbuf, counting as it goes */
        {   XDR keep = sx;
            nodes = instrs = ids = 0;
            xdrmem_create(&sx, (char *)tbuf, sizeof(tbuf), XDR_ENCODE);
            fill(&fa, sizeof(fa));
            fa.ftad_rtcalvlint = (rnd() & 3) ? (int32_t)(rnd() % 1000) : -1;
            if (fa.ftad_rtcalvlint >= 0)
                synthtree(0);
            for (j = 0; j < 3; j++)
                nev[j] = (int32_t)(rnd() % 6);
            for (j = 0; j < nev[0]; j++)
            {   fill(&it, sizeof(it));
                put((proc)xdr_IdxThreadDat, &it);
            }
            for (j = 0; j < nev[1]; j++)
            {   fill(&te, sizeof(te));
                put((proc)xdr_ThrdAnaEvent, &te);
            }
            for (j = 0; j < nev[2]; j++)
            {   fill(&se, sizeof(se));
                put((proc)xdr_SoupUpdEvent, &se);
            }
            seg[0] = (int32_t)(rnd() % 4);
            seg[1] = (int32_t)(rnd() % 4);
            synthseg(seg[0]);
            synthseg(seg[1]);
            tlen = xdr_getpos(&sx);
            sx = keep;
        }
        fa.ftad_thdatara_ctrl.dync_elmused = nev[0];
        fa.ftad_event_ctrl.dync_elmused = nev[1];
        fa.ftad_soupupdevt_ctrl.dync_elmused = nev[2];
        fa.ftad_cpysegbti_ctrl.dync_elmused = seg[0];
        fa.ftad_codsegbti_ctrl.dync_elmused = seg[1];
        fa.ftad_base.btad_callvlintcnt = nodes;
        fa.ftad_base.btad_FilInstrThrd_ct = instrs;
        fa.ftad_base.btad_CalLvlIntByID_ct = ids;
        put((proc)xdr_FilThrdAnaDat, &fa);
        off += xdr_getpos(&sx);
        memcpy(out + off, tbuf, tlen);
        off += tlen;
    }
    h.g_off = (int32_t)off;
    xdrmem_create(&sx, (char *)out, p_head, XDR_ENCODE);
    put((proc)xdr_head_t, &h);
    gi.array.array_len = (u_int)h.n_alloc;
    gi.array.array_val = ix;
    xdrmem_create(&sx, (char *)out + p_head, 4 + h.n_alloc * p_indx,
        XDR_ENCODE);
    put((proc)xdr_GBindx_t, &gi);
    if (!(fp = fopen(name, "wb")) || fwrite(out, 1, off, fp) != (size_t)off)
    {   fprintf(stderr, "synth: cannot write %s\n", name);
        exit(1);
    }
    fclose(fp);
}

int main(int argc, char **argv)
{   int i;

    if (argc >= 2 && !strcmp(argv[1], "vectors"))
    {   vectors();
        return 0;
    }
    if (argc == 3 && !strcmp(argv[1], "synth"))
    {   synth(argv[2]);
        return 0;
    }
    if (argc >= 3 && !strcmp(argv[1], "walk"))
    {   for (i = 2; i < argc; i++)
            walk(argv[i]);
        return 0;
    }
    fprintf(stderr, "usage: xdr-check vectors | synth FILE | walk FILE...\n");
    return 2;
}
