/* s1nn.c - nnx, the S1a variation operator (docs/s1a-sketch.md,
 *          self-improvement sketch section 10)
 *
 *   nnx T  find the complement of template T outward, as adro does; the
 *          25 cells after it are the weights of a network 4-4-1. Its
 *          inputs are the cells at [bx-2], [bx-1], [bx], [bx+1]. With
 *          its output o, [ax] = [bx] if |o| < NnxT, otherwise
 *          [ax] = [bx] XOR (o & mask), mask the low InstBitNum bits.
 *          Decoded by pmovii and copied by MovCopy (instruct.c), as
 *          movix, so it counts toward mov_daught and follows movii's
 *          copy-mutation, flaw and protection rules. Without a match
 *          nothing is written, the flag E is set, and the IP skips T.
 *          No draws.
 *          Sham: the same search, reads and output, then [ax] = [bx].
 *          Both count the execution in ExpCount[EXP_MOVIX] and, when the
 *          copy would change, in ExpCount[EXP_MOVIXNZ] (the S1 counters,
 *          experiment.c); and where the first weight lies, when found:
 *          in the cell's own memory (EXP_NNXOWN), its daughter
 *          (EXP_NNXDAU), another allocated block (EXP_NNXCELL) or free
 *          memory (EXP_NNXFREE).
 *
 * Encoding: a cell value v is the signed number
 * ((v - z) mod 2^b) - 2^(b-1), b = InstBitNum and z = 2 + 2^(b-1), so
 * that not0 (0x02) is 0. Weights, in order: W1 row by row (16), b1 (4),
 * W2 (4), b2 (1). h_j = clamp(floor((W1_j . x + b1_j) / 2^NnxS1),
 * -2^(b-1), 2^(b-1) - 1), o = floor((W2 . h + b2) / 2^NnxS2). Integer
 * only; the shifts are floor divisions written out.
 *
 * NnxS1, NnxS2, NnxT are soup variables, written to soup_out with nnx
 * in the map. Active only when the opcode map names nnx (experiment.c).
 */

#include "license.h"
#include "tierra.h"
#include "globals.h"

#define NNX_IN 4
#define NNX_H 4
#define NNX_W (NNX_IN * NNX_H + NNX_H + NNX_H + 1)    /* 25 */

int32_t NnxS1 = 5, NnxS2 = 5, NnxT = 4;   /* SA3, calibrated (tools/nnx-scan -C) */
bool NnxOn;                 /* the map names nnx */
static int32_t nnxtz;       /* the template size, from pnnx */

/* the signed value of a cell */
static int32_t enc(int32_t v)
{   int32_t m = (int32_t)1 << InstBitNum, h = m / 2;

    return (int32_t)((uint32_t)(v - 2 - h) & (uint32_t)(m - 1)) - h;
}

/* floor(x / 2^s) */
static int32_t floordiv(int32_t x, int32_t s)
{   int32_t d = (int32_t)1 << s, q = x / d;

    return (x % d && x < 0) ? q - 1 : q;
}

/*
 * NnxOut - the network's output for the weights at w and the source
 *          address s (also tools/nnx.py)
 */
int32_t NnxOut(int32_t w, int32_t s)
{   int32_t x[NNX_IN], h[NNX_H], W[NNX_W], i, j, a,
        lo = -((int32_t)1 << (InstBitNum - 1)), hi = -lo - 1;

    for (i = 0; i < NNX_W; i++)
        W[i] = enc(soup[ad(w + i)]);
    for (i = 0; i < NNX_IN; i++)
        x[i] = enc(soup[ad(s - 2 + i)]);
    for (j = 0; j < NNX_H; j++)
    {   a = W[NNX_IN * NNX_H + j];
        for (i = 0; i < NNX_IN; i++)
            a += W[NNX_IN * j + i] * x[i];
        a = floordiv(a, NnxS1);
        h[j] = a < lo ? lo : (a > hi ? hi : a);
    }
    a = W[NNX_W - 1];
    for (j = 0; j < NNX_H; j++)
        a += W[NNX_IN * NNX_H + NNX_H + j] * h[j];
    return floordiv(a, NnxS2);
}

/* decode nnx: movii's registers, then the template after it */
void pnnx(void)
{   int32_t a = ad(ce->c.c->ip + 1), s = 0;

    pmovii();
    while (soup[ad(a + s)] == Nop0 || soup[ad(a + s)] == Nop1)
        s++;
    nnxtz = s;
    is.iip = s + 1;
}

/* the XOR value of this execution, -1 without weights; counts it */
static int32_t nnxmask(void)
{   int32_t a = ad(ce->c.c->ip + 1), f, b, slim, w, o, m;
    int8_t mode = 1;

    ExpCount[EXP_MOVIX]++;
    f = ad(a + nnxtz + 1);  /* as decadr, with no offset */
    b = ad(a - nnxtz - 1);
    slim = Search_limit;
    w = ctemplate(&f, &b, &slim, &mode, nnxtz, 'o', 0);
    if (w < 0)
        return -1;
    if (w >= ce->mm.p && w < ce->mm.p + ce->mm.s)
        ExpCount[EXP_NNXOWN]++;
    else if (ce->md.s && w >= ce->md.p && w < ce->md.p + ce->md.s)
        ExpCount[EXP_NNXDAU]++;
    else if (IsFree(w))
        ExpCount[EXP_NNXFREE]++;
    else
        ExpCount[EXP_NNXCELL]++;
    o = NnxOut(w, is.sval);
    m = (o > -NnxT && o < NnxT) ? 0 :
        (int32_t)((uint32_t)o & ((1u << InstBitNum) - 1));
    if (m)
        ExpCount[EXP_MOVIXNZ]++;
    return m;
}

void nnx(void)
{   int32_t m = nnxmask();

    if (m < 0)
    {   ce->c.c->fl.E = 1;
        return;
    }
    MovCopy(1, m);
}

void nnxsham(void)
{   if (nnxmask() < 0)
    {   ce->c.c->fl.E = 1;
        return;
    }
    MovCopy(1, 0);
}

/*
 * NnxVar - an NnxS1, NnxS2 or NnxT line of a soup file, or a monitor
 *          request for one; returns 1 if the name is one of them
 */
int32_t NnxVar(const int8_t *data, int32_t alterflag, int32_t MonReq)
{   const char *d = (const char *)data;

#define NVAR(NAME, VAR) \
    if (!strncmp(d, NAME " ", sizeof(NAME)) || \
        !strncmp(d, NAME "=", sizeof(NAME))) \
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
    NVAR("NnxS1", NnxS1)
    NVAR("NnxS2", NnxS2)
    NVAR("NnxT", NnxT)
#undef NVAR
    return 0;
}

/* NnxInit - after the opcode map is read (ExpInit) */
void NnxInit(void)
{   int32_t i;

    NnxOn = false;
    for (i = 0; i < InstNum; i++)
        if (id[i].mnid == MN_nnx)
            NnxOn = true;
    if (NnxOn && (NnxS1 < 0 || NnxS1 > 20 || NnxS2 < 0 || NnxS2 > 20 ||
        NnxT < 1))
        porterrmsg(623, (char *)"Tierra NnxInit(): NnxS1 and NnxS2 must "
            "be 0 to 20, NnxT 1 or more", 1);
}

void NnxWriteVars(FILE *ouf)
{   if (!NnxOn)
        return;
    tfprintf(ouf, "NnxS1 = %d\n", NnxS1);
    tfprintf(ouf, "NnxS2 = %d\n", NnxS2);
    tfprintf(ouf, "NnxT = %d\n", NnxT);
}
