/* bookeep.c 30-3-98 bookeeping functions for the Tierra Simulator */
/* Tierra Simulator V5.0: Copyright (c) 1991 - 1998 */
/* Tom Ray & Virtual Life */
/* MemProf labels: #01XX, in use: none */
/* FEError labels: #01XX, in use: 0100-0108 */

#include "license.h"
#include "tierra.h"
#include "globals.h"


/*
 * n a m e
 *
 *  Pcells mc;     mc = mother cell
 *  Pcells nc;     nc = daughter cell
 *  int32_t   eject;  -1 = daughter born into soup,
 *               > -1 = index into IPMap[index]
 *                 of node to which the daughter will be ejected
 *
 * Returns:
 */
void DivideBookeep(Pcells mc, Pcells nc, int32_t eject)
{   int8_t same = 0;
    int32_t flag;

    LastDiv = InstExe;
    if (!mc->d.fecundity && !mc->d.nonslfmut && !mc->d.flaw)
    {   mc->d.d1.flags = mc->d.flags;  /* record metabolic data 1st repl */
        mc->d.d1.inst = mc->d.inst + 1;
        mc->d.d1.instP = mc->d.instP + 1;
        mc->d.d1.mov_daught = mc->d.mov_daught;
    }

    mc->d.fecundity++;
    nc->d.gen.size = nc->mm.s;
    if (GeneBnker)
    {   nc->d.genome = soup + nc->mm.p;
        if (mc->mm.s == nc->mm.s &&       /* if cell breeds true */
            mc->d.mg.s == nc->d.mg.s &&
            mc->d.mg.p == nc->d.mg.p &&
            IsSameGen(nc->d.mg.s, soup + nc->mm.p + nc->d.mg.p,
                soup + mc->mm.p + mc->d.mg.p))
        {   if (mc->d.fecundity == 1)
                nc->d.d1.BreedTrue = mc->d.d1.BreedTrue = 1;
            nc->d.parent = mc->d.parent;
            nc->d.gen = mc->d.gen;
            nc->d.gi = nc->d.origgi = mc->d.gi;
            (sl[nc->d.gen.size]->g[nc->d.origgi]->origpop)++;
            nc->d.hash = mc->d.hash;
            same = 1;
        }
        else /* if daughter is a new genotype (same = 0) */
        {   nc->d.parent = mc->d.gen;  /* this will assign a gen.label */
            nc->d.hash = Hash(nc->d.mg.s, nc->d.genome + nc->d.mg.p);
            flag=(DiskBank)?25:0;
            CheckGenotype(&(nc->d), flag, &siz_sl, &sl);
                /* check .gen files */
            nc->d.origgi = nc->d.gi;
            (sl[nc->d.gen.size]->g[nc->d.origgi]->origpop)++;
            tstrcpy((char *)(&(nc->d.gen.label[0])),
                (const char *)Int2Lbl(nc->d.gi), TARRAYSIZE(nc->d.gen.label));
        }
        DivGenBook(nc, InstExe, reaped, 0, same, 0, 0);
        DivGenBook(mc, InstExe, reaped, 1, same, 0, 0);
    }
    RepNum++;
    BirthNum++;
    if (eject != -1)
    {


        if(ThrdAnaCollTst())
            (ce->cell_thrdanadat.mtad_thdatara.
                mtda_thdatara[is.othreadid]->
                mtdt_basthrdat.tdt_nlocrepl)++;
    }
    else
    {
        if(ThrdAnaCollTst())
            (ce->cell_thrdanadat.mtad_thdatara.
               mtda_thdatara[is.othreadid]->
               mtdt_basthrdat.tdt_locrepl)++;
    }
    nc->d.birthtime = (int32_t) tietime(NULL);
    mc->d.repinst++;
    if(mc->d.mov_daught)
    {   RepInstEffSum += (double) mc->d.repinst / (double) mc->d.mov_daught;
        RepInstSum += mc->d.repinst;
    }
    mc->d.repinst = mc->d.mov_daught = mc->d.mut = 0;
    mc->d.MovOffMin = mc->d.MovOffMax = 0;
    OutDisk((int32_t) 'b', nc->d.gen.size, nc->d.gen.label);
}

/*
 * ReapBookeep - ReapCell gene bank bookeeping
 *
 *     cr - cell to be reaped
 */

void ReapBookeep(
    Pcells cr) /* cell to be reaped */
{   int32_t  i, j;

    OutDisk((int32_t) 'd', cr->d.gen.size, cr->d.gen.label);
    if (cr->ld != 2)
    {
        if (cr->d.fecundity)
        {   FecunditySum += cr->d.fecundity;
        }
        AgeSum += cr->d.inst;
        DeathNum++;
    }
    if (GeneBnker)
        ReapGenBook(cr, 0);

#ifdef MICRO
    if((cr->ld)!=2)
        if (cr == BrkTrapCondBuf.curbrkdat.MicroSlice)
        {   GoBrkClr();
            MC_step=1;
            tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                "cell being monitored has died");
            FEError(-107, NOEXIT, NOWRITE, (char *)(&(Fbuf[0])));
            FEBanner();
            FEStats();
        }
#endif /*MICRO */

    NumCells--;
    InitCell(cr->q.htis.a, cr->q.htis.i, cr);
    if (!NumCells)
    {   if (FreeMemry)
        {   tfree((void *) FreeMemry, MaxFreeBlocks * sizeof(MemFr), 1907);
            FreeMemry = NULL;
        }
        FreeMemry = (MemFr Fp) tcalloc(MaxFreeBlocks, sizeof(MemFr), 1907);
        FreeMemCurrent = SoupSize;
        MemInit();
        for (i = 0; i < NumCelAr; i++)
            for (j = 0; j < CelArSiz; j++)
                InitCell(i, j, &cells[i][j]);
        TopDummy->ld = BottomDummy->ld = 1;
        ce = BottomReap = TopReap = &cells[0][2];
    }
#ifdef MICRO
    if((cr->ld)!=2)
        ChkBrkBd();
#endif
    reaped = 1;
}

/*
 * MutBookeep - do mutation bookeeping for mutation at soup address i
 *
 *     i - address relative to soup start
 *     instrflg - instruction currently executing
 *                (0 = no, non-zero = yes)
 */
void MutBookeep(int32_t i, int32_t instrflg, Pcells **clist, int32_t *nclist)
{   int8_t md;
    Pcells cm;                  /* cell to be mutated */

    if((!GeneBnker)||IsFree(i))
        return;

    WhichCell(i,&cm,&md);
    if((md=='d')||(i<((cm->mm.p)+(cm->d.mg.p)))||
        (i>=((cm->mm.p)+(cm->d.mg.p)+(cm->d.mg.s))))
        return;

    for(i=0;i<(*nclist);i++)
        if(((*clist)[i])==cm)
            break;

    if(i==(*nclist))
    {   (*clist)=(Pcells *)trecalloc((*clist),
            ((*nclist)+1)*sizeof(Pcells *),
            (*nclist)*sizeof(Pcells *),108);
        (*clist)[*nclist]=cm;
        (*nclist)++;
    }

    if(instrflg)
    {   if(cm!=ce)
        {   if((i>=((cm->mm.p)+(cm->d.mg.p)))&&
                (i<((cm->mm.p)+(cm->d.mg.p)+(ce->d.mg.s))))
                cm->d.nonslfmut=1;
        }
        else
            if(cm->d.srctrksw)
                if((i>=((cm->mm.p)+(cm->d.mg.p)))&&
                    (i<((cm->mm.p)+(cm->d.mg.p)+(ce->d.mg.s))))
                    cm->d.nonslfmut=1;
    }
    else
        cm->d.nonslfmut=1;
}

void CellMutBookeep(Pcells *clist, int32_t nclist)
{   int32_t i,flag;
    for(i=0;i<nclist;i++)
    {   ReapGenBook(clist[i],1);
        OutDisk((int32_t) 'd', clist[i]->
            d.gen.size, clist[i]->d.gen.label);
        clist[i]->d.parent = clist[i]->d.gen;
        clist[i]->d.gi = -1;
        tstrcpy((char *)(&(clist[i]->
            d.gen.label[0])), "---", TARRAYSIZE(clist[i]->d.gen.label));
        clist[i]->d.hash=Hash(clist[i]->d.mg.s,
            clist[i]->d.genome+clist[i]->d.mg.p); 
        flag=(DiskBank)?25:0;
        CheckGenotype(&(clist[i]->d), flag, &siz_sl, &sl);
        tstrcpy((char *)(&(clist[i]->d.gen.label[0])),
            (const char *)Int2Lbl(clist[i]->d.gi), TARRAYSIZE(clist[i]->d.gen.label));
        DivGenBook(clist[i], InstExe, reaped, 0, 0, 0, 1);
        OutDisk((int32_t) 'b', clist[i]->d.gen.size, clist[i]->d.gen.label);
        clist[i]->d.mut++;
    }
    tfree(clist,nclist*sizeof(Pcells),108);
}

/*
 * OutDisk - birth/death log - active when OutDisk = 1
 *           writes one line to the break file log on each birth/death
 *
 *     bd   - 'b' - birth, 'd' - death
 *     size - size of creature
 *     label - genotype label
 */
void OutDisk(int32_t bd, int32_t size, int8_t label[4])
{   int32_t ttime;

    if (DiskOut)
    {   if (FirstOutDisk)
        {   FirstOutDisk = 0;
            BrkupCum = 0;
            BrkupCou = 1;
            if (BrkupSiz)
                tsnprintf((char *)(&(Buff[0])), TARRAYSIZE(Buff),
                    "%sbreak.1", GenebankPath);
            else
                tsnprintf((char *)(&(Buff[0])), TARRAYSIZE(Buff),
                    "%stierra.run", GenebankPath);
            oufr = tfopen(&(Buff[0]), (int8_t *)"w");
            if (oufr == NULL)
            {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                    "Tierra OutDisk() 1: file %s not opened, exiting\n", Buff);
                FEError(-100, EXIT, WRITE, (char *)(&(Fbuf[0])));
            }
            BrkupCum += tfprintf(oufr, "%d %c %d", InstExe.i,
                (int8_t) bd, size);
            if (GeneBnker)
                BrkupCum += 1 + tfprintf(oufr, " %s\n", label);
            else
                BrkupCum += 1 + tfprintf(oufr, "\n");
        }
        else
        {   ttime = InstExe.i - lo.time;
            if (ttime < 0)
                ttime += 1000000L;
            TimePop += (double) ttime *(double) NumCells;
            BrkupCum += tfprintf(oufr, "%d", ttime);
            if (lo.bd != bd)
                BrkupCum += tfprintf(oufr, " %c", bd);
            if (lo.size != size)
                BrkupCum += tfprintf(oufr, " %d", size);
            if (GeneBnker && strcmp((const char *)(&(lo.label[0])),
                (const char *)(&(label[0]))))
            {
                BrkupCum += tfprintf(oufr, " %s", label);
            }
            BrkupCum += 1 + tfprintf(oufr, "\n");
            if (BrkupSiz && BrkupCum > BrkupSiz * 1024L)
            {   tfclose(oufr);
                BrkupCum = 0;
                BrkupCou++;
                tsnprintf((char *)(&(Buff[0])), TARRAYSIZE(Buff),
                    "%sbreak.%d", GenebankPath, BrkupCou);
                oufr = tfopen(&(Buff[0]), (int8_t *)"w");
                if (oufr == NULL)
                {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                "Tierra OutDisk() 2: file %s not opened, exiting\n", Buff);
                    FEError(-101, EXIT, WRITE, (char *)(&(Fbuf[0])));
                }
            }
        }
    }
    else
    {   if (FirstOutDisk)
            FirstOutDisk = 0;
        else
        {   ttime = InstExe.i - lo.time;
            if (ttime < 0)
                ttime += 1000000L;
            TimePop += (double) ttime *(double) NumCells;
        }
    }
    lo.bd = (int8_t)bd;
    lo.size = size;
    lo.time = InstExe.i;
    tstrcpy((char *)(&(lo.label[0])),(const char *)(&(label[0])), TARRAYSIZE(lo.label));
}

/*
 * stats - called before plan() at end of million instruction interval
 *         clean up and verify gene bank
 *         update AverageSize, MaxGenPop MaxGenMem
 *         change subnet
 *         update map files on disk
 */

void stats(void)
{   if (GeneBnker)
    {   if (reaped)
        {   GBGarbageCollect();
#ifdef ERRORTIE
            VerifyGB(1,1);
#endif /* ERRORTIE */
        }
        CalcGBStats(sl, siz_sl);
    }
    else
        CalcSoupStats();
    CalcTimeSoup();  /* call this function only on Tierra nodes */
}

/*
 * plan - called before plan() at end of million instruction interval
 *        called after plan() at end of million instruction interval
 *        clean up cell structure
 *        update TPing log
 *        for next million instruction interval, update :
 *           flaw and mutation rates
 *           limits
 *              template search distance
 *              "put" buffer size
 *              daughter memory size
 *        update "plan mode" screen
 *        initialize data collection variables for 
 *           next million instruction interval
 */
void plan(void)
{   int32_t OClock;

    OClock = TierraClock;
    TierraClock = (int32_t) tietime(NULL);
    if (OClock)
    {   FESpeed = TierraClock - OClock;
        if (FESpeed < 1) FESpeed = 1;
        Speed = 1000000L / FESpeed;
        LastSpeedUpdate=TierraClock;
    }
    if (reaped)
        CellsGarbageCollect();  /* call this function only on Tierra nodes */
    /* adjust control variables */
    AdjCtrlVars();

    if(IMode==PLN_STATS)
        FEPlan(1);

    RepInstEffSum = TimePop = 0.;
    RepInstSum = RepNum = DeathNum = 0L;
    AgeSum = BirthNum = 0;


    EjectToSelf = 0L;
    TimeStats = InstExe;
}

/*
 * CalcTimeSoup()
 *
 * calculates these variables for each million instructions elapsed:
 *
 * AvgPop       - average population over the time interval
 * Generations  - estimated number of generations elapsed
 * RepInst      - avg num of inst executed per replication
 * RepInstEff   - avg CPU-cycles / byte executed
 * FecundityAvg - avg fecundity at death
 *
 * Returns: void
 */
void CalcTimeSoup(void)
{   Event TimeSince; /* dummy variable, not used */
    double AvgBD, dt;
    Pcells cr;
    int32_t  i;

    if (InstExe.m)
    {   dt=(double)SubEvent(&InstExe, &TimeStats, &TimeSince);
        AvgBD = (double) (BirthNum + DeathNum) / 2.;
        AvgPop = TimePop/dt;  /* average pop over time-interval */
        if (AvgPop)
            Generations += AvgBD / AvgPop;
        if (RepNum)
        {   RepInst = RepInstSum / RepNum;
            RepInstEff = RepInstEffSum / RepNum;
        }
        else
        {   RepInst=LazyTol*10000;
            RepInstEff=(double)RepInst;
        }
        if (!RepInst)
        {   RepInst=LazyTol*10000;
            RepInstEff=RepInst;
        }
        if (!DeathNum && NumCells)
        {   FecunditySum = AgeSum = 0;
            cr = TopReap;
            for (i = 0; i < NumCells; i++)
            {   FecunditySum += cr->d.fecundity;
                AgeSum += cr->d.inst;
                cr = &cells[cr->q.n_reap.a][cr->q.n_reap.i];
            }
        }
        if((DeathNum)?DeathNum:NumCells)
        {   if (FecunditySum < 0.1)
                FecundityAvg = 1.0;
            else
                FecundityAvg = ((double)FecunditySum)/
                    ((double)((DeathNum)?DeathNum:NumCells));
            AgeAvg = AgeSum / ((DeathNum)?DeathNum:NumCells);
        }
        else
        {   FecundityAvg = 1.0;
            AgeAvg = 0;
        }
    }


    FEDeathNum = DeathNum;
    FEBirthNum = BirthNum;
    FEEjectToSelf = EjectToSelf;
    if (MaxGenMem.size)
        MaxMemry = MaxMemry / MaxGenMem.size;
}

/*
 * CalcAverages - update AverageSize
 *
 */

void CalcAverages(void) /* call this function only on Tierra nodes */
{   int32_t tNumCells = 0, ar, ci;
    Pcells tc;                  /* temporary cell pointer */

    AverageSize = 0;
    for (ar = 0; ar < NumCelAr; ar++)
        for (ci = 0; ci < CelArSiz; ci++)
        {   if (ar == 0 && ci < 2)
                continue;
            tc = &cells[ar][ci];
            if (tc->ld)
            {   tNumCells++;
                AverageSize += tc->d.gen.size;
            }
        }
#ifdef ERRORTIE
    if (tNumCells != NumCells)
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "Tierra CalcAverages() NumCells = %d  count of cells = %d\n",
            NumCells, tNumCells);
        FEError(-102, EXIT, WRITE, (char *)(&(Fbuf[0])));
    }
#endif /* ERRORTIE */
    AverageSize /= tNumCells;
}

/*
 * CalcSoupStats()
 *
 * This function builds a local soup genebank from a scan of the soup
 * call this function only on Tierra nodes
 *
 * Returns: void
 */
void CalcSoupStats(void)
{   int32_t lsiz_sl = 1, flag;
    SList Fp Fp lsl;

    flag=(DiskBank)?25:0;
    lsl = MkGBFromSoup(&lsiz_sl, &lsl, flag);
    CalcGBStats(lsl, lsiz_sl);
    FreeGB(&lsl, &lsiz_sl);
}

/*
 * CalcGBStats(lsl, lsiz_sl)
 *
 * uses data in the rambank to calculate 
 * AverageSize = (tNumCells) ? (AverageSize / tNumCells) : 0;
 *
 * Returns: void
 */
void CalcGBStats(SList Fp Fp lsl, int32_t lsiz_sl)
{   int32_t si, gi, pop, mem, tNumCells;
    Pgl pgl;

    tNumCells=AverageSize=MaxPop=MaxMemry=0;
    for(si=lsiz_sl-1;si>=0;si--)
    {   if(lsl[si])
        {   if(lsl[si]->num_c)
            {   if(GeneBnker)
                {   for(gi=lsl[si]->a_num-1;gi>=0;gi--)
                    {   if(!TNULL(pgl=lsl[si]->g[gi]))
                        {   if((pop=pgl->pop))
                            {   mem=pop*si;
                                if(pop>MaxPop)
                                {   MaxPop=pop;
                                    MaxGenPop.size=si;
                                    tstrcpy((char *)(&(MaxGenPop.
                                        label[0])), (const char *)
                                        Int2Lbl(gi), TARRAYSIZE(MaxGenPop.label));
                                }
                                if (mem>MaxMemry)
                                {   MaxMemry=mem;
                                    MaxGenMem.size=si;
                                    tstrcpy((char *)(&(MaxGenMem.label[0])),
                                        (const char *)Int2Lbl(gi), TARRAYSIZE(MaxGenMem.label));
                                }
                                AverageSize+=mem;
                                tNumCells+=pop;
                            }
                        }
                    }
                }
                else
                {   tNumCells+=lsl[si]->num_c;
                    AverageSize+=lsl[si]->num_c*si;
                }
            }
        }
    }
    if(tNumCells!=NumCells)
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "Tierra CalcGBStats() NumCells = %d  count of cells = %d\n",
            NumCells, tNumCells);
        FEError(-103, EXIT, WRITE, (char *)(&(Fbuf[0])));
    }
    AverageSize=(tNumCells)?(AverageSize/tNumCells):0;
}

/*
 * CalcGBMaxes - up MaxPop, MaxMemry, MaxGenPop, MaxGenMem
 *
 *     lsl - SList pointer array (rambank)
 *     lsiz_sl - size of SList pointer array
 *
 */
void CalcGBMaxes(SList Fp Fp lsl, int32_t lsiz_sl)
{   int32_t si, gi, pop, mem;
    Pgl pgl;

    MaxPop = MaxMemry = 0;
    for (si = lsiz_sl - 1; si >= 0; si--)  /* each size class */
    {   if (lsl[si] && lsl[si]->num_c)
        {   for (gi = lsl[si]->a_num - 1; gi >= 0; gi--)  /* each genotype */
            {   if((!TNULL(pgl=lsl[si]->g[gi]))&&(pop=pgl->pop))
                {   mem = pop * si;
                    if (pop > MaxPop)
                    {   MaxPop = pop;
                        MaxGenPop.size = si;
                        tstrcpy((char *)(&(MaxGenPop.label[0])),
                            (const char *)Int2Lbl(gi), TARRAYSIZE(MaxGenPop.label));
                    }
                    if (mem > MaxMemry)
                    {   MaxMemry = mem;
                        MaxGenMem.size = si;
                        tstrcpy((char *)(&(MaxGenMem.label[0])),
                            (const char *)Int2Lbl(gi), TARRAYSIZE(MaxGenMem.label));
                    }
                }
            }
        }
    }
}

/*
 * FreeGB - free ram bank (gene bank)
 *
 *     lsl - pointer to SList pointer array (rambank)
 *     lsiz_sl - pointer to size of SList pointer array
 *
 */
void FreeGB(SList Fp Fp Fp lsl, int32_t *lsiz_sl)
{   int32_t si;
    int32_t gi;
    Pgl tgl;

    if(!(*lsl))
        return;

    for(si=0; si<(*lsiz_sl); si++)  /* for each size */
    {   if((*lsl)[si])
        {   if((*lsl)[si]->num_c)
                NumSizes--;
            if((*lsl)[si]->g)
            {   for(gi=0; gi<((*lsl)[si]->a_num); gi++)  /* for each gen */
                {   if(!TNULL(tgl=(*lsl)[si]->g[gi]))
                    {   if(tgl->pop)
                            NumGenotypes--;
                        FreeThrdAnaDat(&(tgl->glst_thrdanadat));
                        if(tgl->genome)
                        {   FreeGenome(tgl);
                            tgl->genome=NULL;
                        }
                        if(tgl->gbits)
                        {   FreeGenBits(tgl);
                            tgl->gbits=NULL;
                        }
                        tfree((void *)((*lsl)[si]->g[gi]),
                            sizeof(GList), 1402);
                        (*lsl)[si]->g[gi]=NULL;
                    }
                }
                tfree((void *)((*lsl)[si]->g),
                    (*lsl)[si]->a_num * sizeof(Pgl), 1401);
                (*lsl)[si]->g=NULL;
            }
            if((*lsl)[si]->hash)
            {   tfree((void *)((*lsl)[si]->hash),
                    ((*lsl)[si]->a_num)*sizeof(int32_t), 1405);
                (*lsl)[si]->hash=NULL;
            }
            FreeGenDef(&((*lsl)[si]->slst_gendef),
                &((*lsl)[si]->genelkup), si);
            tfree((void *)(*lsl)[si], sizeof(SList), 1400);
            (*lsl)[si]=NULL;
        }
    }
    tfree((void *)(*lsl), (*lsiz_sl)*sizeof(SList Fp), 1903);
    (*lsl)=NULL;
    *lsiz_sl=0;
    if(NumGenotypes||NumSizes)
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "Tierra FreeGB(): NumGenotypes = %d  NumSizes = %d\n",
            NumGenotypes, NumSizes);
        FEError(-104, EXIT, WRITE, (char *)(&(Fbuf[0])));
    }
}

/*
 * MkGBFromSoup - make gene bank from soup
 *
 *  lsl - pointer to SList pointer array (rambank)
 *  lsiz_sl - pointer to size of SList pointer array
 *  flag - arg to CheckGenotype
 *      : bit 0 : check .gen files
 *      : bit 1 : check .tmp files
 *      : bit 2 : check files even if rambank does not indicate presence
 *                of genotype on disk (used for startup of old or new soups).
 *      : bit 3 : use all files in the genebank to assemble the list in
 *                the rambank.  Each time a new size is checked, all genomes of 
 *                that size in the genebank will become listed in the rambank 
 *                as being on the disk (used for startup of old soups and for 
 *                cumulative genebanks).  However, the genomes will remain on 
 *                disk until they are actually accessed, at which time they 
 *                will be placed in the genebank in RAM.
 *      : bit 4 : when reading a file from the disk genebank, zero bit 1 of the
 *                tgl->bits field, otherwise preserve it.
 *
 */
SList Fp Fp MkGBFromSoup(int32_t *lsiz_sl, SList Fp Fp Fp lsl, int32_t flag)
{   int32_t si, ar, ci, i, tNumCells=0;
    int32_t gi;
    Pgl tgl;
    Pcells tc;                  /* temporary cell pointer */

    (*lsiz_sl)=1;
    NumSizes=NumGenotypes=0;
    (*lsl)=(SList Fp Fp)tcalloc(1, sizeof(SList Fp), 1903);
    for(ar=0; ar<NumCelAr; ar++)
        for(ci=0; ci<CelArSiz; ci++)
        {   if((ar==0)&&(ci<2))
                continue;
            tc=&cells[ar][ci];
            if(tc->ld)
            {   si=tc->d.gen.size;
                gi=tc->d.gi;
                tNumCells++;
                if(GeneBnker&&(gi<0))
                {   tc->d.hash=Hash(tc->d.mg.s, (tc->d.genome)+(tc->d.mg.p));
                    CheckGenotype(&(tc->d), flag, lsiz_sl, lsl);
                    tstrcpy((char *)(&(tc->d.gen.label[0])),
                        (const char *)Int2Lbl(tc->d.gi), TARRAYSIZE(tc->d.gen.label));
                    gi=tc->d.gi;
                }
                tc->d.origgi=tc->d.gi;
                if(si>=(*lsiz_sl))
                {   (*lsl)=(SList Fp Fp)trecalloc((void *)(*lsl),
                        (si+1)*sizeof(SList Fp),
                        (*lsiz_sl)*sizeof(SList Fp), 1903);
                    (*lsiz_sl)=si+1;
                }
                if(!(*lsl)[si])
                {   (*lsl)[si]=(SList Fp)tcalloc(1, sizeof(SList), 1400);
                    if(GeneBnker)
                    {   ((*lsl)[si]->g)=(Pgl Fp)
                            tcalloc(gi+1, sizeof(Pgl), 1401);
                        ((*lsl)[si]->hash)=(int32_t Fp)
                            tcalloc(gi+1, sizeof(int32_t), 1405);
                        ((*lsl)[si]->a_num)=gi+1;
                    }
                }
#ifdef ERRORTIE
                if(!(*lsl)[si]->num_c)
                {   if ((*lsl)[si]->num_g)
                        FEError(-105, NOEXIT, NOWRITE,
           "Tierra MkGBFromSoup() !(*lsl)[si]->num_c but (*lsl)[si]->num_g");
                }
#endif /* ERRORTIE */
                if(!(*lsl)[si]->num_c)
                    NumSizes++;
                ((*lsl)[si]->num_c)++;
                if(GeneBnker)
                {   if(gi>=((*lsl)[si]->a_num))
                    {   ((*lsl)[si]->g)=(Pgl Fp)
                            trecalloc((void *)((*lsl)[si]->g),
                            (gi+1)*sizeof(Pgl),
                            ((*lsl)[si]->a_num)*sizeof(Pgl), 1401);
                        ((*lsl)[si]->hash)=(int32_t Fp)
                            trecalloc((void *)((*lsl)[si]->hash),
                            (gi+1)*sizeof(int32_t),
                            ((*lsl)[si]->a_num)*sizeof(int32_t), 1405);
                        ((*lsl)[si]->a_num)=gi+1;
                        InitDynArr((DynArr *)(&((*lsl)[si]->
                            slst_gendef)), sizeof(GenDef), 0);
                    }
                    if(TNULL((*lsl)[si]->g[gi]))
                    {   ((*lsl)[si]->g[gi])=(Pgl)
                            tcalloc(1, sizeof(GList), 1402);
                        InitThrdAnaDat(&((*lsl)[si]->
                            g[gi]->glst_thrdanadat));
                    }
                    tgl=(*lsl)[si]->g[gi];
                    if(!tgl->genome)
                    {   AllocGenome(tgl,si);
                        for (i=0; i<si; i++)
                            tgl->genome[i]=tc->d.genome[i];
                    }
                    if(!tgl->gbits)
                        AllocGenBits(tgl,si);
                    if(!tgl->pop)
                    {   (*lsl)[si]->num_g++;
                        NumGenotypes++;
                    }

                    /* update size class average */
                    /* reproduction efficiency */
                    /* daughter 1 */
                    if(tgl->d1.instP)
                    {   if(tgl->d1.mov_daught)
                        {   (sl[si]->AvgRpdEff[0])=
                                (((sl[si]->AvgRpdEff[0])*
                                ((double)(sl[si]->AvgEffCnt[0])))+
                                (((double)(tgl->d1.instP))/
                                ((double)(tgl->d1.mov_daught))))/
                                ((double)((sl[si]->AvgEffCnt[0])+1));
                            (sl[si]->AvgEffCnt[0])++;
                        }
                    }
                    /* daughter 2 */
                    if(tgl->d2.instP)
                    {   if(tgl->d2.mov_daught)
                        {   (sl[si]->AvgRpdEff[1])=
                                (((sl[si]->AvgRpdEff[1])*
                                ((double)(sl[si]->AvgEffCnt[1])))+
                                (((double)(tgl->d2.instP))/
                                ((double)(tgl->d2.mov_daught))))/
                                ((double)((sl[si]->AvgEffCnt[1])+1));
                            (sl[si]->AvgEffCnt[1])++;
                        }
                    }

                    (tgl->hash)=(*lsl)[si]->hash[gi]=tc->d.hash;
                    (tgl->gen.size)=(tc->d.gen.size);
                    tstrcpy((char *)(&(tgl->gen.label[0])),
                        (const char *)Int2Lbl(gi), TARRAYSIZE(tgl->gen.label));
                    tgl->originC=tietime(NULL);
                    tgl->originI=InstExe;
                    tgl->parent=tc->d.parent;
                    tgl->bits=0;
                    tgl->max_cpus=0;
                    if(reaped)
                    {   tgl->MaxPropPop=1.0/((float)NumCells);
                        tgl->MaxPropInst=((float)si)/((float)SoupSize);
                        tgl->MaxPop=1;
                        tgl->mpp_time=InstExe;
                    }
                    tgl->ploidy=tc->d.ploidy;
                    tgl->pop++;
                    ((*lsl)[si]->g[tc->d.origgi]->origpop)++;
                }
            }
        }
#ifdef ERRORTIE
    if (tNumCells!=NumCells)
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "Tierra MkGBFromSoup() NumCells = %d  count of cells = %d\n",
            NumCells, tNumCells);
        FEError(-106, EXIT, WRITE, (char *)(&(Fbuf[0])));
    }
#endif /* ERRORTIE */
    return *lsl;
}

/*
 * CellsGarbageCollect - clean up cell structure
 *
 */

void CellsGarbageCollect(void)
{   int32_t ar, ci;
    int8_t LInUse = 0, PInUse = 0;
    Pcells tc;                  /* temporary cell pointer */
    CellInd htis, mtis = { 0 };  /* mtis: set and used only with MicroSlice */

    htis.a = ce->q.htis.a;
    htis.i = ce->q.htis.i;
    if(BrkTrapCondBuf.curbrkdat.MicroSlice)
    {   mtis.a=BrkTrapCondBuf.curbrkdat.MicroSlice->q.htis.a;
        mtis.i=BrkTrapCondBuf.curbrkdat.MicroSlice->q.htis.i;
    }

    if (NumCelAr <= 2)
        return;
    ar = NumCelAr - 2;  /* check for use in penultimate cells array */
    for (ci = 0; ci < CelArSiz; ci++)
    {   if (cells[ar][ci].ld)
        {   PInUse = 1;
            break;
        }
    }
    if (PInUse)
        return;
    ar = NumCelAr - 1;  /* check for use in last cells array */
    for (ci = 0; ci < CelArSiz; ci++)
    {   if (cells[ar][ci].ld)
        {   LInUse = 1;
            break;
        }
    }
    if (LInUse)
        return;

    if (cells[ar])  /* free the last cells array */
    {   for (ci = 0; ci < CelArSiz; ci++)
        {   tc = &cells[ar][ci];
            if (tc->c.ar)
            {   tfree((void *) (tc->c.ar), tc->c.n * sizeof(Cpu), 1902);
                tc->c.ar = NULL;
            }
            if (tc->c.sig.sig)
            {   tfree((void *) (tc->c.sig.sig), tc->c.sig.siz * sizeof(int8_t),
                    706);
                tc->c.sig.siz = 0;
                tc->c.sig.sig = NULL;
            }
#ifdef IO
            FreePGbf(&(tc->c.pg.pgb_put));
            FreePGbf(&(tc->c.pg.pgb_get));
#endif /* IO */
        }
        tfree((void *) cells[ar], CelArSiz * sizeof(TCell), 1901);
        cells[ar] = NULL;
    }
    NumCelAr--;
    cells = (Pcells Fp) trecalloc((void *) cells,
        (uint32_t) NumCelAr * sizeof(Pcells Fp),
        (uint32_t) (NumCelAr + 1) * sizeof(Pcells Fp), 1900);
    CellsSize = NumCelAr * CelArSiz;
    ce = &cells[htis.a][htis.i];
    if(BrkTrapCondBuf.curbrkdat.MicroSlice)
        BrkTrapCondBuf.curbrkdat.MicroSlice=&cells[mtis.a][mtis.i];
}

/*
 * The host cache (Phase 3b, step 1).
 *
 * WhoIs asks FindHost for the cell that owns a soup address outside the
 * current cell. FindHost walks the slicer queue, which took about 77 % of
 * the run time. Cell memory never overlaps, so the owner is unique, and
 * the last answer stays right until a cell gets or loses memory or enters
 * or leaves the slicer queue. Every such change calls HostMapChanged,
 * which starts a new generation; a cached answer is used only in the
 * generation it was found in, and only while the address is still in that
 * cell's memory. With HOSTCHECK (meson -Dhostcheck=true) every cached
 * answer is compared with FindHost's, and a difference stops the run.
 */
static uint64_t hostgen = 1;      /* generation of the ownership state */
static uint64_t hostcachegen;     /* generation of the cached answer */
static Pcells hostcachecell;
static int32_t hostcachetype;     /* 1 = adult memory, 2 = daughter memory */

/*
 * HostMapChanged - a cell got or lost soup memory, or entered or left the
 *                  slicer queue: forget the cached host
 */
void HostMapChanged(void)
{   hostgen++;
}

static Pcells FindHostCached(int32_t target, int32_t *hosttype)
{   Pcells c = hostcachecell;

    if (c && hostcachegen == hostgen &&
        ((hostcachetype == 1 && target >= c->mm.p &&
          target < c->mm.p + c->mm.s) ||
         (hostcachetype == 2 && c->md.s && target >= c->md.p &&
          target < c->md.p + c->md.s)))
    {   *hosttype = hostcachetype;
#ifdef HOSTCHECK
        {   int32_t t;
            Pcells f = FindHost(target, &t);

            if (f != c || t != hostcachetype)
            {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                    "Tierra host cache: address %d, cache %d, scan %d",
                    target, hostcachetype, t);
                FEError(-1460, EXIT, NOWRITE, (char *)(&(Fbuf[0])));
            }
        }
#endif /* HOSTCHECK */
        return c;
    }
    c = FindHost(target, hosttype);
    if (*hosttype)
    {   hostcachecell = c;
        hostcachetype = *hosttype;
        hostcachegen = hostgen;
    }
    return c;
}

/*
 * WhoIs - identify relation of given soup address to given cell
 *
 * input
 *    cp      - pointer to pointer to cell
 *    target  - address relative to soup start
 *    hoffset - pointer to offset relative to host start
 *
 * output
 *    returns (address is in):
 *       0 - same cell
 *       1 - own daughter
 *       2 - another cell
 *       3 - daughter of another cell
 *       4 - free memory
 *    *cp - pointer to cell containing address
 *    *hoffset - offset relative to host start
 *
 */
uint32_t WhoIs(
    Pcells Fp cp, /* pointer to pointer to cell */
    int32_t target,
    int32_t *hoffset)
{   int32_t mmp=ce->mm.p;
    int32_t mdp=ce->md.p;
    int32_t mds=ce->md.s;
    int32_t notcurceldgtr=0;
    uint32_t hofsttyp=-1;
    int32_t hosttype;

    if((target>=mmp)&&(target<(mmp+(ce->mm.s))))
    {   (*hoffset)=target-mmp;
        hofsttyp=0;  /* same cell */
        (*cp)=ce;
    }
    else
    {   if(mds)
            if((target>=mdp)&&(target<(mdp+mds)))
            {   (*hoffset)=target-mdp;
                hofsttyp=1;  /* daughter cell */
                (*cp)=ce;
            }
            else
                notcurceldgtr=1;
        else
            notcurceldgtr=1;
        if(notcurceldgtr)
        {   (*cp)=FindHostCached(target, &hosttype);
            switch(hosttype)
            {   case 1: /* adult */
                    hofsttyp=2;
                    (*hoffset)=target-((*cp)->mm.p);
                    break;
                case 2: /* daughter */
                    hofsttyp=3;
                    (*hoffset)=target-((*cp)->md.p);
                    break;
                default: /* free memory */
                    hofsttyp=4;
                    (*hoffset)=target-mmp;
                    break;
            }
        }
    }
    (*hoffset)=ad(*hoffset); 
    return hofsttyp;
}

/*
 * IsSameGen - compare two genomes of the same size
 *
 *  size - size of genomes
 *  g1   - genome 1
 *  g2   - genome 2
 *
 * returns : 0 - genomes are different
 *           1 - genomes are identical
 *
 */
int8_t IsSameGen(int32_t size, FpInst g1, FpInst g2) /* compare two genomes */
{   int32_t i;

    for (i = 0; i < size; i++)
        if (*(g1 + i) != *(g2 + i))
                return 0;
    return 1;
}

/*
 * AdjCtrlVars - for next million instruction interval, update :
 *                  flaw and mutation rates
 *                  limits
 *                     template search distance
 *                     "put" buffer size
 *                     daughter memory size
 */
void AdjCtrlVars(void) /* adjust control variables */
{   CalcFlawRates();
    if (JmpSouTra)
        RateJmpSou = (int32_t) (2 * JmpSouTra * AverageSize);
    Search_limit = (int32_t) (SearchLimit * AverageSize);
    Search_limit=(AbsSearchLimit>0)?((AbsSearchLimit>
        Search_limit)?AbsSearchLimit:Search_limit):Search_limit;
    Put_limit = (int32_t) (PutLimit * AverageSize);
    MalLimit = MalTol * AverageSize;
    if (MalLimit >= SoupSize)
        MalLimit = SoupSize - 1;
}

/*
 * AdjCtrlVars - for next million instruction interval, update 
 *                  flaw and mutation rates
 */
void CalcFlawRates(void)
{   int32_t pop_gen_time;
    double prob_of_hit;

    if (GenPerMovMut)
        RateMovMut = (int32_t) 2L * GenPerMovMut * AverageSize * PLOIDY;
    if (InstExe.m)
        pop_gen_time=(int32_t)(AvgPop*RepInst);
    else
    {   RepInst = 10L * AverageSize;
        pop_gen_time = (AverageSize) ?
            (RepInst * (SoupSize / (4L * AverageSize))) : 0;
    }
    prob_of_hit = (double) AverageSize / (double) SoupSize;
    if (GenPerBkgMut)
        RateMut=(int32_t)(((double)pop_gen_time)*2.0*
            ((double)GenPerBkgMut)*prob_of_hit);
    if (GenPerFlaw)
        RateFlaw = (int32_t) RepInst * GenPerFlaw * 2L;
}
#ifdef EXEINSTSIZTIMSLC
void AllocCellGenBits(nc)
Pcells nc;
{   (nc->d.cellgenbits)=(CellGenBits *)
        thcalloc(nc->mm.s, sizeof(CellGenBits), 109);
}
void FreeCellGenBits(cp)
Pcells cp;
{   if(cp->d.cellgenbits)
        tfree((void *)(cp->d.cellgenbits),
            (cp->mm.s)*sizeof(CellGenBits), 109);
}
void MarkCellGenBitExe(cp, addr)
Pcells cp;
int32_t addr;
{   int32_t curcelofst;
    CellGenBits InstExedBit=1<<INSTEXECD;
    CellGenBits *cellgenbits;
    int32_t mgp=ce->d.mg.p;
    curcelofst=addr-(ce->mm.p);
    if((curcelofst>=mgp)&&((curcelofst)<(mgp+(ce->d.mg.s))))
    {   cellgenbits=&((cp->d.cellgenbits)[curcelofst]);
        if(!((*cellgenbits)&InstExedBit))
        {   (*cellgenbits)|=InstExedBit;
            (cp->d.ExeSegSiz)++;
        }
    }
}
void ReadCellGenBits(inf, cp)
FILE *inf;
Pcells cp;
{   AllocCellGenBits(cp);
    tfread((int8_t Fp)(cp->d.cellgenbits),
        sizeof(CellGenBits), cp->mm.s, inf);
}
void SaveCellGenBits(ouf, cp)
FILE *ouf;
Pcells cp;
{   tfwrite((int8_t Fp)(cp->d.cellgenbits),
        sizeof(CellGenBits), cp->mm.s, ouf);
    FreeCellGenBits(cp);
}
#endif /* EXEINSTSIZTIMSLC */
