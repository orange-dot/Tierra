/* @(#)ttools.c    1.1 11/15/94 */
/* ttools.c 30-3-98 histogram routines for the Tierra Simulator */
/* Tierra Simulator V5.0: Copyright (c) 1991 - 1998 */
/* Dan Pirone, Tom Ray & Virtual Life, originally written by Dan Pirone
 * MemProf labels: #21XX, in use: 2100-2101
 * FEError labels: #21XX, in use: 2102-2110 2113
 */

#include "tierra.h"
#include "globals.h"


static int bg_compare P_((const void *i, const void *j));
static int hs_compare P_((const void *i, const void *j));
static int hg_compare P_((const void *i, const void *j));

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
static int hg_compare(i, j)
const void *i, *j;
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
static int hs_compare(i, j)
const void *i, *j;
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
static int bg_compare(i, j)
const void *i, *j;
{   return ((((size_buf *)i)->lbl)<(((size_buf *)j)->lbl))?(-1):1;
}

/*
 * n a m e
 *
 * description
 *
 * Returns:
 */
size_buf *InitSizeQuery(size_class, num_spec)
    I32s size_class;
    int num_spec;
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
void DispSizeQuery(buf, num_spec, size_class)
    size_buf *buf;
    int num_spec;
    I32s size_class;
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
        tsprintf((char *)(&(Fbuf[0])), "U/D-page up/down  q-quit->");
        FEPrintf(HLP_X, HLP_Y, 1, 0, (char *)(&(Fbuf[0])));
        cc = (I8s)FEGetch(HLP_X+strlen((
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
void DispQueryPage(querypgidx, buf, displinecnt, num_spec, size_class)
    int *querypgidx;
    size_buf *buf;
    int displinecnt;
    int num_spec;
    I32s size_class;
{   int qbufidx, displine, maxquerypgidx, scrnline;

    maxquerypgidx = (displinecnt > num_spec) ? 0 : num_spec - displinecnt;
    (*querypgidx) = ((*querypgidx) < 0) ?
        0 : (((*querypgidx) > maxquerypgidx) ?
        maxquerypgidx : (*querypgidx));

    /* clear display area */
#if FRONTEND == BASIC
    FEClrmsg(PLN_Y, "");
    FEBanner();
    FEStats();
#endif /* FRONTEND == BASIC */

    /* display query heading */
    tsprintf((char *)(&(Fbuf[0])), "Gene:    #  Mem Errs   Move  Bits\n");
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
                tsprintf((char *)(&(Fbuf[0])),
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
void query_species(num)
    I32s num;
{   I32s num_ent = 0, nnn = 0, ci, t, n_star = 0;
    I32s maxhistostrt;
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
                    Hist[nnn].size = (I32u)ci;
                    Hist[nnn].lbl = (I32s)t;  /* int form of label */
                    if (IMode == GEN_EFF)
                    {   Hist[nnn].count = (I32s) reprodeff;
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
                Hist[nnn].size = (I32u)ci;
                if (IMode == SIZ_EFF)
                {   Hist[nnn].count = (I32s) reprodeff;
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
        (FRONTEND==STDIO)?((I8s *)"") :
        (((INTERFACE == BASICB) || (INTERFACE == BASICM) ||
        (INTERFACE == BASICW)) ?(I8s *)
"                       Press Any Key for Menu ...                           "
:(I8s *)
"                    Press Interrupt Key for Menu ...                        "
        ));

    for (t = histostrtidx, i = 0; t < histostrtidx + histodsplnct; t++, i++)
    {   if (Hist[t].count < 1)
            continue;
        Buff[0] = '*';
        Buff[1] = '\0';
        n_star = (I32s)(HistNStars * Hist[t].count);
              Hist[t].nstar = (I8u) n_star;
        if ((IMode == GEN_HIST) || (IMode == GEN_EFF))
        {   if ((t > 0) && (Hist[t].size == Hist[t - 1].size))
            {   if (IMode == GEN_HIST)
                {   tsprintf((char *)(&(Fbuf[0])), "      %3s %6d | ",
                        Int2Lbl(Hist[t].lbl), Hist[t].count);
                }
                else
                {   tsprintf((char *)(&(Fbuf[0])), "      %3s %6.3f | ",
                        Int2Lbl(Hist[t].lbl), Hist[t].dblcount);
                }
                FEPrintf(PLN_X, PLN_Y + i, 0, 0, (char *)(&(Fbuf[0])));
                if (TierraLog && HistPrint)
                    tfprintf(tfp_log, (char *)(&(Fbuf[0])));
            }
            else
            {   if (IMode == GEN_HIST)
                {   tsprintf((char *)(&(Fbuf[0])), " %5hd%3s %6d | ",
                        Hist[t].size, Int2Lbl(Hist[t].lbl),
                        Hist[t].count);
                }
                else
                {   tsprintf((char *)(&(Fbuf[0])), " %5hd%3s %6.3f | ",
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
            {   tsprintf((char *)(&(Fbuf[0])), "%5hd %3hd %6d | ",
                    Hist[t].size, sl[Hist[t].size]->num_g,
                    Hist[t].count);
            }
            else
            {   tsprintf((char *)(&(Fbuf[0])), "%5hd %3hd %6.3f | ",
                    Hist[t].size, sl[Hist[t].size]->num_g,
                    Hist[t].dblcount);
            }
            FEPrintf(PLN_X, PLN_Y + i, 0, 0, (char *)(&(Fbuf[0])));
            if (TierraLog && HistPrint)
                tfprintf(tfp_log, (char *)(&(Fbuf[0])));
        }

        for(ci=0;ci<n_star;ci++)
            strcat((char *)(&(Buff[0])),"*");
        tsprintf((char *)(&(Fbuf[0])), "%s\n", Buff);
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

#if FRONTEND == BASIC

/*
 * n a m e
 *
 * description
 *
 * Returns:
 */
void query_spec_d(size, lbl)
    I32s size, lbl;
{   I32s l, n, tcount, maxhistostrt, pinflag;
    I32s i;
    double dbltcount=0.0;
    I32s empty = 0;
    I8s old_n_star, ns_dlta;
    int maxbarlen;

    maxbarlen = fe_width - 20;
    pinflag = 0;
    if ((size > (siz_sl - 1)) || (size < 0))
        return;
    if ((Hist == NULL) || (!histodsplnct))
    {   query_species(fe_lines);
        return;
    }

    maxhistostrt = histoentcnt - histodsplnct;
    histostrtidx = (histostrtidx < 0) ?
        0 : ((histostrtidx > maxhistostrt) ?
        maxhistostrt : histostrtidx);

    Buff[0] = '*';
    Buff[1] = '\0';
    for (n = histostrtidx, i = 0; n < histostrtidx + histodsplnct; n++, i++)
    {   if((((I32s)(Hist[n].size))>=0)&&(((I32s)(Hist[n].size))<siz_sl))
        {   if (TNULL(sl[Hist[n].size]))
            {   empty++;
                continue;
            }
        }
        else
        {   empty++;
            continue;
        }
        if ((IMode == GEN_HIST) || (IMode == GEN_EFF))
        {   if(((Hist[n].lbl)>=0)&&
                ((Hist[n].lbl)<(sl[Hist[n].size]->a_num)))
            {   if (TNULL(sl[Hist[n].size]->g[Hist[n].lbl]))
                {   empty++;
                    tcount = 0;
                    dbltcount = 0.0;
                }
                else
                {   if (IMode == GEN_EFF)
                    {   if (!EffDaught)
                        {   dbltcount = (sl[Hist[n].size]->
                                g[Hist[n].lbl]->d1.mov_daught) ?
                                (((double) (sl[Hist[n].size]->
                                        g[Hist[n].lbl]->d1.instP)) /
                                ((double) (sl[Hist[n].size]->
                                        g[Hist[n].lbl]->d1.mov_daught))) : 0.0;
                        }
                        else
                        {   dbltcount = (sl[Hist[n].size]->
                                g[Hist[n].lbl]->d2.mov_daught) ?
                                (((double) (sl[Hist[n].size]->
                                        g[Hist[n].lbl]->d2.instP)) /
                                ((double) (sl[Hist[n].size]->
                                        g[Hist[n].lbl]->d2.mov_daught))) : 0.0;
                        }
                        tcount =  (I32s)dbltcount;
                    }
                    else
                    {   tcount = sl[Hist[n].size]->g[Hist[n].lbl]->pop;
                    }
                }
            }
            else
            {   empty++;
                tcount = 0;
                dbltcount = 0.0;
            }
        }
        else if (IMode == SIZM_HIST)
        {   tcount = size * sl[Hist[n].size]->num_c;
        }
        else
        {   if (IMode == SIZ_EFF)
            {   dbltcount = sl[Hist[n].size]->AvgRpdEff[EffDaught];
                tcount =  (I32s)dbltcount;
            }
            else
            {   tcount = sl[Hist[n].size]->num_c;
            }
        }
        if(tcount<1)
        {   if((++empty)>3)
            {   query_species(fe_lines);
                return;
            }
        }
        if (Hist[n].size == (I32u)size)
        {   if (((IMode == GEN_HIST) || (IMode == GEN_EFF)) &&
                (Hist[n].lbl != lbl))
                continue;

            old_n_star = Hist[n].nstar;
            l=(I32s)(HistNStars*tcount);
            if (l > maxbarlen)
            {   Hist[n].nstar = maxbarlen;
                pinflag = 1;
            }
            else
            {   Hist[n].nstar = (I8u)l;
            }
            ns_dlta = Hist[n].nstar - old_n_star;
            if (ns_dlta < 0)
                for(l=0;l<((-1)*ns_dlta);l++,strcat(
                    (char *)(&(Buff[0])),(const char *)" "));
            if ((IMode == GEN_HIST) || (IMode == GEN_EFF))
            {   if (IMode == GEN_HIST)
                {   tsprintf((char *)(&(Fbuf[0])), "%6d", tcount);
                }
                else
                {   tsprintf((char *)(&(Fbuf[0])), "%6.3f", dbltcount);
                }
                FEPrintf(PLN_X + 10, PLN_Y + i, 0, 0, (char *)(&(Fbuf[0])));
            }
            else
            {   if ((IMode == SIZ_HIST) || (IMode == SIZM_HIST))
                {   tsprintf((char *)(&(Fbuf[0])), "%3hd %6d",
                        sl[Hist[n].size]->num_g, tcount);
                }
                else
                {   tsprintf((char *)(&(Fbuf[0])), "%3hd %6.3f",
                        sl[Hist[n].size]->num_g, dbltcount);
                }
                FEPrintf(PLN_X + 6, PLN_Y + i, 0, 0, (char *)(&(Fbuf[0])));
            }
            if (Hist[n].nstar && !ns_dlta && !pinflag)
                break;
            if (ns_dlta >= 0)
            {   for(l=0;l<ns_dlta;l++,strcat((char *)
                    (&(Buff[0])),(const char *)"*"));
                if (pinflag)
                    Buff[(int)ns_dlta] = '+';
                ns_dlta = 0;
            }
            tsprintf((char *)(&(Fbuf[0])), "%s\n", Buff);
            FEPrintf((PLN_X + 19 + old_n_star + ns_dlta), PLN_Y + i, 0, 0,
                (char *)(&(Fbuf[0])));
        }
    }
}

#endif /* FRONTEND == BASIC */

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



void T_sig_read(sig)
int sig;


{   FILE *inf;
    I8s data[85];
    sigset_t SigSaveSet;

    FEError(-2102, NOEXIT, NOWRITE,
        "==========================================================");
    tsprintf((char *)(&(Fbuf[0])),
        "TIERRA: re-read soup_in (%s) ...", soup_fn);
    FEError(-2103, NOEXIT, NOWRITE, (char *)(&(Fbuf[0])));
    inf = tfopen(soup_fn, (I8s *)"r");
    if (inf == NULL)
    {   tsprintf((char *)(&(Fbuf[0])),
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
        {   tsprintf((char *)(&(Fbuf[0])),
                "Tierra T_sig_read() bad soup_in line: %s", data);
            FEError(-2105, NOEXIT, NOWRITE, (char *)(&(Fbuf[0])));
        }
        tfgets(data, 84, inf);
    }

    FEError(-2106, NOEXIT, NOWRITE,
        "==========================================================");
    ToggleLog(TierraLog, &tfp_log, (I8s *)TIERRALOGNAME, &tielogpos);
#ifdef NET
    ToggleLog(PingDatLog, &ping_fp, (I8s *)TPINGLOGNAME, &tpinglogpos);
#endif /* NET */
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



void T_sig_write(sig)
int sig;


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



void T_sig_info(sig)
int sig;



{   I32s t_hist_print = HistPrint;

    if (!HistPrint)
        HistPrint = 1L;
    tsprintf((char *)(&(Fbuf[0])),
        "InstExe.m    = %6d  InstExec.i = %6d  NumCells = %4d\n",
        InstExe.m, InstExe.i, NumCells);
    FEPrintf(MSG_X, MSG_Y, 0, 0, (char *)(&(Fbuf[0])));
    if (GeneBnker)
    {   tsprintf((char *)(&(Fbuf[0])),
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
void FESoupImage(fp, x, y, n)
    FILE *fp;
    I32s x, y, n;
{   I32s addr, fsz, sz;
    Pcells cp;
    I8s tmd;
    float cpb;

    if(!fp&&((fp=tfopen((I8s *)"soup.img", (I8s *)"w")) == NULL))
        FEError(-2113, NOEXIT, NOWRITE,
            "FESoupImage - can't open file soup.img\n");
    addr = 0;
    cpb = (float) (x * y) / (float) SoupSize;  /* char per byte */
    fsz = (I32s)(cpb * (MinCellSize - 1));  /* chars per Free step */
    while (1)
    {   if (IsFree(addr))
        {   FEPrintSI(fp, addr, x, n, fsz, 0);  /* 0 is char for Free */
            addr += MinCellSize - 1;
        }
        else
        {   WhichCell(addr, &cp, &tmd);  /*chars for this size */
            sz = cpb * (tmd == 'm') ? cp->mm.s : cp->md.s;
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
void FEPrintSI(fp, addr, x, n, sz, md)
    FILE *fp;
    I32s x, addr, n, sz, md;
{   I32s l;
    I8s ch;

    ch = (md) ? ((md == 'm') ? ('A' + (sz % n)) : ('a' + (sz % n))) : '.';
    for (l = 0; l < sz; l++)
        tfprintf(fp, "%c", ch);
    if (((addr % x) + sz) > x)
        tfprintf(fp, "\n");
}
