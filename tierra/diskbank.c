/* @(#)diskbank.c 1.16 2/13/95 */
/* diskbank.c 30-3-98 disk genebank manager for the Tierra Simulator */
/* Tierra Simulator V5.0: Copyright (c) 1991 - 1998 */
/* Tom Ray & Virtual Life */
/* MemProf labels: #04XX, in use: */
/* FEError labels: #04XX, in use: 0400-0401 */

#include "license.h"
#include "tierra.h"
#include "globals.h"
#include "observer_proto.h"    /* OBS_EV_*, for ObsEvent */


static void GetSmpFilNam (int8_t* dirnam,
    int32_t size, int8_t *label, int8_t *nambuf, size_t namsiz);

/*
 * Inject - Injects a genome into the soup
 *
 * FpInst g;      pointer to genome
 * int32_t size;     size of genome
 * Mem  mg;       genetic memory location and size
 * int32_t sad;      suggested address for placement of genome
 * int32_t tol;      tolerance placement of genome
 * int32_t disk;     1 = this genome comes from the disk
 * float *rrpi;   reap rand prop for injection
 * int32_t immigrant;    1 = immigrant
 * uint32_t immsrcnode; immigrant source node
 *
 * Returns: Pcells cp;
 * pointer to cell struct where injected creature will go
 */
Pcells Inject(FpInst g, int32_t size, Mem mg, int32_t sad, int32_t tol, int32_t disk,
    float * rrpi, int32_t immigrant, uint32_t immsrcnode)
{   float tReapRndProp = ReapRndProp;
    int32_t j, flag, allocmemptr;
    Pcells cp = NULL;
    /* pointer to cell struct where injected creature will go */
    FpInst si;

    if(size<=SoupSize)
    {   if ((allocmemptr = MemAlloc(size, sad, tol)) >= 0)
        {   cp = GetFreeCell();
            cp->ld = 1;
            cp->d.gen.size = cp->mm.s = size;
            cp->d.mg = mg;
            ReapRndProp = *rrpi;  /* allocate the needed memory */
            cp->mm.p = allocmemptr;
            HostMapSync(cp);    /* hostmap.c (Phase 3b) */
            ReapRndProp = tReapRndProp;
            si = cp->d.genome = soup + cp->mm.p;
            for (j = 0; j < cp->c.n; j++)
                cp->c.ar[j].ip = cp->mm.p;
            EntBotSlicer(cp);
            EntBotReaper(cp);
            cp->d.is = 1;

            memcpy(si, g, size*sizeof(Instruction));

            if (GeneBnker)  /* determine genotype, record in genebanker */
            {   cp->d.hash = Hash(cp->d.mg.s, cp->d.genome + cp->d.mg.p);
                if (DiskBank)  /* new hash due to mutation */
                {   flag = 21;
                    if (CumGeneBnk)
                        SetBit((uint32_t *) & flag, 3, I32UONE);
                }
                else
                    flag = 0;
                CheckGenotype(&(cp->d), flag, &siz_sl, &sl);
                cp->d.origgi = cp->d.gi;
                (sl[size]->g[cp->d.origgi]->origpop)++;
                cp->d.parent = sl[size]->g[cp->d.gi]->parent;
                tstrcpy((char *)(&(cp->d.gen.label[0])),
                    (const char *)Int2Lbl(cp->d.gi), TARRAYSIZE(cp->d.gen.label));


                DivGenBook(cp, InstExe, reaped, 0, 0, disk, 0);
                /* observer.c: the injection, for lineages (reads only) */
                ObsEvent(OBS_EV_INJECT, cp->d.parent.size,
                    cp->d.parent.label, OBS_NOORIGIN, cp->d.gen.size,
                    cp->d.gen.label, ObsOrigin(cp->d.gen.size, cp->d.gi));
             }

            OutDisk((int32_t) 'b', cp->d.gen.size, cp->d.gen.label);
            BirthNum++;


            LastDiv = InstExe;
            if (NumCells == 1)
            {   CalcAverages();
                AdjCtrlVars();
            }
#ifdef EXEINSTSIZTIMSLC
            AllocCellGenBits(cp);
#endif /* EXEINSTSIZTIMSLC */
        }
    }
    return cp;
}

/*
 * InjectFromBank - inject genome from disk bank
 *
 * crit      - genotype name "<size><label>"
 * sad       - suggested address for placement of genome
 * tol       - tolerance placement of genome
 * injectnum - number of copys to inject
 *
 * returns : actual number of copies injected
 *
 */
int32_t InjectFromBank(
    int8_t *crit,
    int32_t sad, /* suggested address for placement of genome */
    int32_t tol, /* tolerance placement of genome */
    int32_t injectnum) /* number of creatures to be injected */
{   float rrpi;
    int32_t size, i, actnuminject, tNumCellsMin;
    GList *g;
    Pcells cp;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

    actnuminject = 0;
    g = GetAGen(crit);
    if (g == NULL)
        return actnuminject;

#ifdef SIGBLOCK
    SigSaveSet = TSigBlock(SigSet);
#endif /* SIGBLOCK */
    sscanf((const char *)crit, (const char *)"%d", &size);
#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

    tNumCellsMin = NumCellsMin;
    NumCellsMin = 0;
    for (i = 0; i<injectnum; i++)
    {   rrpi = (float)1.0;
        while (!(cp=Inject(g->genome, size,
           g->mg, sad, tol, 1, &rrpi, 0,0)))
        {   if (reaper(1, -1, REAP_SOUP_FULL))
                break;
        }
        cp->d.birthtime = (int32_t) tietime(NULL);

#ifdef EXEINSTSIZTIMSLC
        cp->d.PExeSegSiz=cp->d.mg.s;
#endif /* EXEINSTSIZTIMSLC */
        actnuminject++;
        if (sad >= 0 && sad < SoupSize)
        {   sad += size;
            sad = ad(sad);
        }
    }
    NumCellsMin = tNumCellsMin;
    FreeGen(g);
    return actnuminject;
}

/*
 * GetAGen - read genome from disk bank
 *           searches for both temporary and permanent archives
 *
 * crit      - genotype name "<size><label>"
 *
 * returns : pointer to GList structure with genome in it
 *           0 on failure
 *
 */
GList *GetAGen(int8_t *crit)
{   GList *g;

    if (!(g = GetAGenExt(crit, (int8_t *)".gen")))
    {   if (!(g = GetAGenExt(crit, (int8_t *)".tmp")))
        {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "genome not found");
            FEError(-400, NOEXIT, NOWRITE, (char *)(&(Fbuf[0])));
        }
    }
    return g;
}


/*
 * GetAGenExt - read genome from disk bank
 *              searches for specified archive type
 *
 * crit - genotype name "<size><label>"
 * ext  - ".gen" - check permanent archive
 *        ".tmp" - check temporary archive
 *
 *
 * returns : pointer to GList structure with genome in it
 *           0 on failure
 *
 */
GList *GetAGenExt(int8_t *crit, int8_t *ext)
{   int32_t size;
    int32_t n;
    GList *g = NULL;
    char cpath[128], gen[4];
    FILE *fp = NULL;
    head_t head;
    indx_t *indx = NULL, *tindx;
#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet = TSigBlock(SigSet);
#endif /* SIGBLOCK */
    sscanf((const char *)crit, (const char *)"%d%3s", &size, gen);
#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

    tsnprintf(cpath, TARRAYSIZE(cpath), "%s%.4d%s", GenebankPath, size, ext);
    if ( (fp = open_ar((int8_t *)(&(cpath[0])), size, 0)) != 0 )
    {   head = read_head(fp);
        if ( (indx = read_indx(fp, &head)) != 0 )
        {   if ((n = (int32_t)find_gen(indx,
                (int8_t *)(&(gen[0])), head.n)) != head.n)
            {   tindx = &indx[n];
                g = get_gen(fp, &head, tindx, n);
            }
            else
            {
#ifdef SIGBLOCK
                TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
                return NULL;
            }
            thfree((void *) indx, head.n_alloc * sizeof(indx_t), 600);
        }
        tfclose(fp);
    }
    return g;
}

/*
 * extract - extract genome of given cell from soup into gene bank
 *
 * si - size of genome to be extracted
 * virtextr - 0 - real extraction
 *            1 - virtual extraction - already in gene bank
 * gi - genotype index of genome to be extracted
 * tadatrdy - 0 =  not called for "thread analysis ready"
 *            1 =  called for "thread analysis ready"
 *
 */
void extract(int32_t si, int32_t virtextr, int32_t gi, int32_t tadatrdy)
{   Pgl g;
    FILE *fp;
    head_t head;
    indx_t *indx;

    if (!DiskBank)
        virtextr = 1;
    isolate = 0;
    g = sl[si]->g[gi];
    if (g->pop)
    {   if (virtextr)
            tsnprintf((char *)(&(ExtrG[0])), TARRAYSIZE(ExtrG), "%.4d%s @ %d v",
                g->gen.size, g->gen.label, (GeneBnker)?g->pop:0);
        else
            tsnprintf((char *)(&(ExtrG[0])), TARRAYSIZE(ExtrG), "%.4d%s @ %d",
                g->gen.size, g->gen.label, (GeneBnker)?g->pop:0);
        tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "extract: %s\n", ExtrG);
        FEPrintf(MSG_X, MSG_Y, 0, 0, (char *)(&(Fbuf[0])));
        if (TierraLog)
            tfprintf(tfp_log, "ex = %s\n", ExtrG);
    }
    if (virtextr)
        return;

/* open an archive, if it does not exist, create it */

    if(tadatrdy)
    {   GetSmpFilNam(&(GenebankPath[0]),si,
            &(g->gen.label[0]), &(SmplNam[0]), TARRAYSIZE(SmplNam));
        tsnprintf((char *)(&(Buff[0])), TARRAYSIZE(Buff),"%s.smp", &(SmplNam[0]));
    }
    else
        tsnprintf((char *)(&(Buff[0])), TARRAYSIZE(Buff),
            "%s%.4d.gen", GenebankPath, si);
    
    if (!(fp = open_ar(&(Buff[0]), si, -1)))
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "Tierra extract() Unable to open extract file %s", Buff);
        FEError(-401, EXIT, WRITE, (char *)(&(Fbuf[0])));
    }
    head = read_head(fp);
    indx = read_indx(fp, &head);
    add_gen(fp, &head, &indx, g);
    if (indx)
    {   thfree((void *) indx, head.n_alloc * sizeof(indx_t), 600);
        indx = NULL;
    }
    tfclose(fp);
    if(!tadatrdy)
       NumGenDG++;
#ifdef MONKIM
    tsnprintf(MDFEStatsBuf.ExtrG_gen, TARRAYSIZE(MDFEStatsBuf.ExtrG_gen), "%.4d%s", g->gen.size, g->gen.label);
    MDFEStatsBuf.ExtrG_pop = g->pop;
#endif /* MONKIM */
}

/*
 * GetSmpFilNam - get sample file name
 *
 * dirnam - pointer gene bank directory name string
 * size   - genotype size
 * label  - pointer to genotype label string
 * nambuf - pointer to sample file name buffer
 * namsiz - its size (Phase 3, step 7)
 */
static void GetSmpFilNam(int8_t *dirnam, int32_t size, int8_t *label,
    int8_t *nambuf, size_t namsiz)
{   int32_t seq, bufpsn, i;
    struct stat statbuf;
    int8_t smpnambuf[81];
    static char *extarr[]={"", ".smp", ".tmp", ".gen", ".tie"};

    for(seq=0;;seq++)
    {   tsnprintf((char *)nambuf, namsiz, "%s%.4d%s", dirnam, size, label);
        bufpsn=strlen((const char *)nambuf);
        if(seq)
            tsnprintf((char *)(&(nambuf[bufpsn])), namsiz - (size_t)(bufpsn), "_%d", seq);
        for(i=0;i<(sizeof(extarr)/sizeof(extarr[0]));i++)
        {   tsnprintf((char *)(&(smpnambuf[0])), TARRAYSIZE(smpnambuf),
                "%s%s", nambuf, extarr[i]);
            if(!tstat((char *)(&(smpnambuf[0])), &statbuf))
                break;
        }
        if(i==(sizeof(extarr)/sizeof(extarr[0])))
            break;
    }
}
