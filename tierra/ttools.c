/* @(#)ttools.c    1.1 11/15/94 */
/* ttools.c 30-3-98 histogram routines for the Tierra Simulator */
/* Tierra Simulator V5.0: Copyright (c) 1991 - 1998 */
/* Dan Pirone, Tom Ray & Virtual Life, originally written by Dan Pirone
 * MemProf labels: #21XX, in use: 2100-2101
 * FEError labels: #21XX, in use: 2102-2110 2113
 */

#include "tierra.h"
#include "globals.h"


static int bg_compare (const void *i, const void *j);
static int hs_compare (const void *i, const void *j);
static int hg_compare (const void *i, const void *j);

/*-----------------------------------------------------------------------*/
/*-----------------------------------------------------------------------*/
/* routines for query_species */
/*-----------------------------------------------------------------------*/

/*
 * n a m e
 *
 * description
 *
 * Returns:
 */
static int hg_compare(const void *i, const void *j)
{   return((HistSortOrder==FREQ_GEN)?(((IMode==GEN_EFF)?
        ((((HistType *)j)->dblcount)==(((HistType *)i)->
        dblcount)):((((HistType *)j)->count)==((
        (HistType *)i)->count)))?(((((HistType *)i)->
        size)==(((HistType *)j)->size))?((((
        (HistType *)i)->lbl)<(((HistType *)j)->lbl))?
        (-1):1):(((((HistType *)i)->size)<((
        (HistType *)j)->size))?(-1):1)):(
        (IMode==GEN_EFF)?(((((HistType *)i)->dblcount)<
        (((HistType *)j)->dblcount))?(-1):1):((
        (((HistType *)j)->count)<(((HistType *)i)->count))?
        (-1):1))):(((((HistType *)i)->size)==((
        (HistType *)j)->size))?(((((HistType *)i)->lbl)<
        (((HistType *)j)->lbl))?(-1):1):((((
        (HistType *)i)->size)<(((HistType *)j)->size))?(-1):1)));
}

/*
 * n a m e
 *
 * description
 *
 * Returns:
 */
static int hs_compare(const void *i, const void *j)
{   return((HistSortOrder==FREQ_SIZE)?(((IMode==SIZ_EFF)?
        ((((HistType *)i)->dblcount)==(((HistType *)j)->
        dblcount)):((((HistType *)i)->count)==(((
        HistType *)j)->count)))?(((((HistType *)i)->
        size)<(((HistType *)j)->size))?(-1):1):((IMode==
        SIZ_EFF)?(((((HistType *)i)->dblcount)<(((
        HistType *)j)->dblcount))?(-1):1):(((((
        HistType *)j)->count)<(((HistType *)i)->count))?
        (-1):1))):(((((HistType *)i)->size)==(((
        HistType *)j)->size))?((IMode==SIZ_EFF)?(((((
        HistType *)i)->dblcount)<(((HistType *)j)->
        dblcount))?(-1):1):(((((HistType *)j)->count)<
        (((HistType *)i)->count))?(-1):1)):(((((
        HistType *)i)->size)<(((HistType *)j)->size))?(-1):1)));
}

/*
 * n a m e
 *
 * description
 *
 * Returns:
 */
static int bg_compare(const void *i, const void *j)
{   return ((((size_buf *)i)->lbl)<(((size_buf *)j)->lbl))?(-1):1;
}

/*
 * n a m e
 *
 * description
 *
 * Returns:
 */
size_buf *InitSizeQuery(int32_t size_class, int num_spec)
{   size_buf *buf;
    int qbufidx, genidx;

    buf = (size_buf *) thcalloc(num_spec, sizeof(size_buf), 2100);
    qbufidx = 0;
    for (genidx = 0; genidx < sl[size_class]->a_num; genidx++)
    {   if (sl[size_class]->g[genidx])
        {   if (sl[size_class]->g[genidx]->pop)
            {   buf[qbufidx].lbl = genidx;
                buf[qbufidx].count =
                    sl[size_class]->g[genidx]->pop;
                buf[qbufidx].moves =
                    sl[size_class]->g[genidx]->d1.mov_daught;
                buf[qbufidx].flags =
                    sl[size_class]->g[genidx]->d1.flags;
                buf[qbufidx].bits = sl[size_class]->g[genidx]->bits;
                qbufidx++;
            }
        }
    }

    /* sort by genome */
    qsort(buf, qbufidx, sizeof(size_buf), bg_compare);

    return buf;
}

/*
 * n a m e
 *
 * description
 *
 * Returns:
 */
void DispSizeQuery(size_buf *buf, int num_spec, int32_t size_class)
{   int querypgidx, loopflag, displinecnt;
    char cc;

    displinecnt=LINES-PLN_Y-3;
    querypgidx = 0;
    loopflag = 1;
    while (loopflag)
    {

        /* display query page */
        DispQueryPage(&querypgidx, buf, displinecnt, num_spec, size_class);

        /* menu bar - page up, page down, quit */
        tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "U/D-page up/down  q-quit->");
        FEPrintf(HLP_X, HLP_Y, 1, 0, (char *)(&(Fbuf[0])));
        cc = (int8_t)FEGetch(HLP_X+strlen((
            const char *)(&(Fbuf[0]))), HLP_Y);

        switch (cc)
        {   case 'U':
            querypgidx += displinecnt;
            break;
        case 'D':
            querypgidx -= displinecnt;
            break;
        case 'q':
            loopflag = 0;
            break;
        default:
            break;
        }
    }
}

/*
 * n a m e
 *
 * description
 *
 * Returns:
 */
void DispQueryPage(int *querypgidx, size_buf *buf, int displinecnt,
    int num_spec, int32_t size_class)
{   int qbufidx, displine, maxquerypgidx, scrnline;

    maxquerypgidx = (displinecnt > num_spec) ? 0 : num_spec - displinecnt;
    (*querypgidx) = ((*querypgidx) < 0) ?
        0 : (((*querypgidx) > maxquerypgidx) ?
        maxquerypgidx : (*querypgidx));

    /* clear display area */

    /* display query heading */
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "Gene:    #  Mem Errs   Move  Bits\n");
    FEPrintf(PLN_X, PLN_Y, 0, 0, (char *)(&(Fbuf[0])));
    if (TierraLog && HistPrint)
        tfprintf(tfp_log, (char *)(&(Fbuf[0])));

    /* display query lines */
    displine = 0;
    for(;;)
    {   qbufidx = (*querypgidx) + displine;
        scrnline = (PLN_Y + displine) + 1;
        if (qbufidx < num_spec)
        {   if (displine < displinecnt)
            {   WritEcoB(buf[qbufidx].bits, Buff);
                tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                    "%-3s %6d  %3d  %3d    %3d  %s\n",
                    Int2Lbl(buf[qbufidx].lbl), buf[qbufidx].count,
                    (100*buf[qbufidx].count*size_class)/SoupSize,
                    buf[qbufidx].flags, buf[qbufidx].moves, Buff);
                FEPrintf(PLN_X, scrnline, 0, 0, (char *)(&(Fbuf[0])));
                if (TierraLog && HistPrint)
                    tfprintf(tfp_log, (char *)(&(Fbuf[0])));
                displine++;
            }
            else
                break;
        }
        else
            break;
    }
    if (TierraLog && HistPrint)
    {
        tfflush(tfp_log);
    }
}

/*
 * n a m e
 *
 * description
 *
 * Returns:
 */
void query_species(int32_t num)
{   int32_t num_ent = 0, nnn = 0, ci, t, n_star = 0;
    int32_t maxhistostrt;
    double reprodeff=0.0;

    int i;

    if ((NumSizes < 1) || (num < 2))
        return;
    if (Hist)
    {   thfree((void *) Hist, HistAlocSiz, 2101);
        Hist = (HistType *) NULL;
        HistAlocSiz = 0;
    }
    Max_hits = -1;
    if ((IMode == GEN_HIST) || (IMode == GEN_EFF))
        num_ent = NumGenotypes;
    else
        num_ent = NumSizes;
    Hist = (HistType *) thcalloc((num_ent + 1), sizeof(HistType), 2101);
    HistAlocSiz = (num_ent + 1) * sizeof(HistType);
    for (nnn = 0, ci = 1; (ci < siz_sl && nnn < num_ent); ci++)
    {   if (!TNULL(sl[ci]) && sl[ci]->num_c)
        {   if ((IMode == GEN_HIST) || (IMode == GEN_EFF))
            {   for (t = 0; t < sl[ci]->a_num; t++)
                {   if (IMode == GEN_EFF)
                    {   if (TNULL(sl[ci]->g[t]))
                            continue;
                        if (!EffDaught)
                        {   reprodeff = (sl[ci]->g[t]->d1.mov_daught) ?
                                (((double) (sl[ci]->g[t]->d1.instP)) /
                                ((double) (sl[ci]->g[t]->
                                        d1.mov_daught))) : 0.0;
                        }
                        else
                        {   reprodeff = (sl[ci]->g[t]->d2.mov_daught) ?
                                (((double) (sl[ci]->g[t]->d2.instP)) /
                                ((double) (sl[ci]->g[t]->
                                        d2.mov_daught))) : 0.0;
                        }
                        if (reprodeff == 0.0)
                            continue;
                    }
                    else
                    {   if ((TNULL(sl[ci]->g[t])) || (sl[ci]->g[t]->pop < 1))
                            continue;
                    }
                    Hist[nnn].size = (uint32_t)ci;
                    Hist[nnn].lbl = (int32_t)t;  /* int form of label */
                    if (IMode == GEN_EFF)
                    {   Hist[nnn].count = (int32_t) reprodeff;
                        Hist[nnn].dblcount = reprodeff;
                    }
                    else
                        Hist[nnn].count = sl[ci]->g[t]->pop;
                    if (Hist[nnn].count >= Max_hits)
                        Max_hits = Hist[nnn].count;
                    nnn++;
                }
            }
            else
            {   if (IMode == SIZ_EFF)
                {   reprodeff = sl[ci]->AvgRpdEff[EffDaught];
                    if (reprodeff == 0.0)
                        continue;
                }
                Hist[nnn].size = (uint32_t)ci;
                if (IMode == SIZ_EFF)
                {   Hist[nnn].count = (int32_t) reprodeff;
                    Hist[nnn].dblcount = reprodeff;
                }
                else
                    Hist[nnn].count = sl[ci]->num_c;
                if (Hist[nnn].count >= Max_hits)
                    Max_hits = Hist[nnn].count;
                nnn++;
            }
        }       /* end of valid size class */
    }
    if ((Max_hits) < 1)
        return;
    histoentcnt = nnn;
    nnn = ((nnn > num_ent) ? num_ent : nnn);
    nnn = ((nnn > num) ? num : nnn);
    nnn = ((nnn > fe_lines - PLN_Y) ? fe_lines - PLN_Y : nnn);
    histodsplnct = nnn;

    maxhistostrt = histoentcnt - histodsplnct;
    histostrtidx = (histostrtidx < 0) ?
        0 : ((histostrtidx > maxhistostrt) ?
        maxhistostrt : histostrtidx);

    if (IMode == SIZM_HIST)
        for (t = histostrtidx; t < histostrtidx + histodsplnct; t++)
        {   Hist[t].count *= Hist[t].size;
            if (Hist[t].count >= Max_hits)
                Max_hits = Hist[t].count;
        }
    if ((IMode == GEN_HIST) || (IMode == GEN_EFF))  /* sort top num, by size */
        qsort(Hist, histoentcnt, sizeof(HistType), hg_compare);
    else        /* sort top num, by size */
        qsort(Hist, histoentcnt, sizeof(HistType), hs_compare);


    Hist = (HistType *) threcalloc((void *) Hist,
        (histostrtidx + histodsplnct + 1) * sizeof(HistType),
        (num_ent + 1) * sizeof(HistType), 2101);
    HistAlocSiz = (histostrtidx + histodsplnct + 1) * sizeof(HistType);
    HistSize = nnn;
    HistNStars = ((float) (fe_width - 20) / (float) Max_hits);
    FEClrmsg(PLN_Y,
        (FRONTEND==STDIO)?((int8_t *)"") :
        (((INTERFACE == BASICB) || (INTERFACE == BASICM) ||
        (INTERFACE == BASICW)) ?(int8_t *)
"                       Press Any Key for Menu ...                           "
:(int8_t *)
"                    Press Interrupt Key for Menu ...                        "
        ));

    for (t = histostrtidx, i = 0; t < histostrtidx + histodsplnct; t++, i++)
    {   if (Hist[t].count < 1)
            continue;
        Buff[0] = '*';
        Buff[1] = '\0';
        n_star = (int32_t)(HistNStars * Hist[t].count);
              Hist[t].nstar = (uint8_t) n_star;
        if ((IMode == GEN_HIST) || (IMode == GEN_EFF))
        {   if ((t > 0) && (Hist[t].size == Hist[t - 1].size))
            {   if (IMode == GEN_HIST)
                {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "      %3s %6d | ",
                        Int2Lbl(Hist[t].lbl), Hist[t].count);
                }
                else
                {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "      %3s %6.3f | ",
                        Int2Lbl(Hist[t].lbl), Hist[t].dblcount);
                }
                FEPrintf(PLN_X, PLN_Y + i, 0, 0, (char *)(&(Fbuf[0])));
                if (TierraLog && HistPrint)
                    tfprintf(tfp_log, (char *)(&(Fbuf[0])));
            }
            else
            {   if (IMode == GEN_HIST)
                {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), " %5hd%3s %6d | ",
                        Hist[t].size, Int2Lbl(Hist[t].lbl),
                        Hist[t].count);
                }
                else
                {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), " %5hd%3s %6.3f | ",
                        Hist[t].size, Int2Lbl(Hist[t].lbl),
                        Hist[t].dblcount);
                }
                FEPrintf(PLN_X, PLN_Y + i, 0, 0, (char *)(&(Fbuf[0])));
                if (TierraLog && HistPrint)
                    tfprintf(tfp_log, (char *)(&(Fbuf[0])));
            }
        }
        else
        {   if ((IMode == SIZ_HIST) || (IMode == SIZM_HIST))
            {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "%5hd %3hd %6d | ",
                    Hist[t].size, sl[Hist[t].size]->num_g,
                    Hist[t].count);
            }
            else
            {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "%5hd %3hd %6.3f | ",
                    Hist[t].size, sl[Hist[t].size]->num_g,
                    Hist[t].dblcount);
            }
            FEPrintf(PLN_X, PLN_Y + i, 0, 0, (char *)(&(Fbuf[0])));
            if (TierraLog && HistPrint)
                tfprintf(tfp_log, (char *)(&(Fbuf[0])));
        }

        for(ci=0;ci<n_star;ci++)
            {   size_t l = strlen((const char *)(&(Buff[0])));    /* bounded */
                tsnprintf((char *)(&(Buff[l])), TARRAYSIZE(Buff) - l, "*");
            }
        tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "%s\n", Buff);
        FEPrintf((PLN_X + 19), PLN_Y + i, 0, 0, (char *)(&(Fbuf[0])));
        if (TierraLog && HistPrint)
            tfprintf(tfp_log, (char *)(&(Fbuf[0])));
    }
    if (TierraLog && HistPrint)
    {   tfprintf(tfp_log, "\n");
        tfflush(tfp_log);
    }
}               /* end of query_species */

/*-----------------------------------------------------------------------*/


#ifdef SIGBLOCK

/*-----------------------------------------------------------------------*/
/*-----------------------------------------------------------------------*/
/* THIS CODE IS NOT FINISHED  */

/*
 * n a m e
 *
 * description
 *
 * Returns:
 */



void T_sig_read(int sig)
{   FILE *inf;
    int8_t data[85];
    sigset_t SigSaveSet;

    FEError(-2102, NOEXIT, NOWRITE,
        "==========================================================");
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "TIERRA: re-read soup_in (%s) ...", soup_fn);
    FEError(-2103, NOEXIT, NOWRITE, (char *)(&(Fbuf[0])));
    inf = tfopen(soup_fn, (int8_t *)"r");
    if (inf == NULL)
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "Tierra T_sig_read() GetSoupIn: file %s not opened, exiting",
            soup_fn);
        FEError(-2104, EXIT, WRITE, (char *)(&(Fbuf[0])));
    }
    tfgets(data, 84, inf);

    SigSaveSet = TSigBlock(SigSet);
    sscanf((const char *)data, (const char *)"tierra core:");
    TSigRelease(SigSaveSet);

    tfgets(data, 84, inf);  /* blank line */
    tfgets(data, 84, inf);
    while (strlen((const char *)data) > 3)
    {   if (!GetAVar(data, 2, 0, sizeof(data)))
        {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                "Tierra T_sig_read() bad soup_in line: %s", data);
            FEError(-2105, NOEXIT, NOWRITE, (char *)(&(Fbuf[0])));
        }
        tfgets(data, 84, inf);
    }

    FEError(-2106, NOEXIT, NOWRITE,
        "==========================================================");
    ToggleLog(TierraLog, &tfp_log, (int8_t *)TIERRALOGNAME, &tielogpos);
}

/*-----------------------------------------------------------------------*/
/*-----------------------------------------------------------------------*/
/* THIS CODE IS NOT FINISHED  */

/*
 * n a m e
 *
 * description
 *
 * Returns:
 */



void T_sig_write(int sig)
{   FEError(-2107, NOEXIT, NOWRITE,
        "==========================================================");
    FEError(-2108, NOEXIT, WRITE, "TIERRA: writing soup ...");
    FEError(-2109, NOEXIT, NOWRITE,
        "==========================================================");
}

/*-----------------------------------------------------------------------*/
/*-----------------------------------------------------------------------*/
/* THIS CODE IS NOT FINISHED  */

/*
 * n a m e
 *
 * description
 *
 * Returns:
 */



void T_sig_info(int sig)
{   int32_t t_hist_print = HistPrint;

    if (!HistPrint)
        HistPrint = 1L;
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "InstExe.m    = %6d  InstExec.i = %6d  NumCells = %4d\n",
        InstExe.m, InstExe.i, NumCells);
    FEPrintf(MSG_X, MSG_Y, 0, 0, (char *)(&(Fbuf[0])));
    if (GeneBnker)
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "NumGenotypes =   %4d  NumSizes   =   %4d\n",
            NumGenotypes, NumSizes);
        FEPrintf(MSG_X, MSG_Y + 1, 0, 0, (char *)(&(Fbuf[0])));
    }
    query_species(20);
    HistPrint = t_hist_print;
}
#endif /* SIGBLOCK */

/*
 * n a m e
 *
 * description
 *
 * Returns:
 */
void FESoupImage(FILE *fp, int32_t x, int32_t y, int32_t n)
{   int32_t addr, fsz, sz;
    Pcells cp;
    int8_t tmd;
    float cpb;

    if(!fp&&((fp=tfopen((int8_t *)"soup.img", (int8_t *)"w")) == NULL))
        FEError(-2113, NOEXIT, NOWRITE,
            "FESoupImage - can't open file soup.img\n");
    addr = 0;
    cpb = (float) (x * y) / (float) SoupSize;  /* char per byte */
    fsz = (int32_t)(cpb * (MinCellSize - 1));  /* chars per Free step */
    while (1)
    {   if (IsFree(addr))
        {   FEPrintSI(fp, addr, x, n, fsz, 0);  /* 0 is char for Free */
            addr += MinCellSize - 1;
        }
        else
        {   WhichCell(addr, &cp, &tmd);  /*chars for this size */
            /* V6.02 wrote cpb * (tmd == 'm') ? mm.s : md.s, which groups as
             * (cpb * (tmd == 'm')) ? mm.s : md.s, the same as below
             * (probably not the intent: cpb * (mm.s or md.s)). It only
             * affects the soup display; kept as it behaves (Phase 3). */
            sz = (cpb != 0 && tmd == 'm') ? cp->mm.s : cp->md.s;
            FEPrintSI(fp, addr, x, n, sz, tmd);
            addr += cp->mm.s + 1;
        }
        if (addr >= SoupSize)
            break;
        addr = ad(addr);
    }
    tfclose(fp);
}

/*
 * n a m e
 *
 * description
 *
 * Returns:
 */
void FEPrintSI(FILE *fp, int32_t addr, int32_t x, int32_t n, int32_t sz, int32_t md)
{   int32_t l;
    int8_t ch;

    ch = (md) ? ((md == 'm') ? ('A' + (sz % n)) : ('a' + (sz % n))) : '.';
    for (l = 0; l < sz; l++)
        tfprintf(fp, "%c", ch);
    if (((addr % x) + sz) > x)
        tfprintf(fp, "\n");
}
