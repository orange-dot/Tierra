/* @(#)tierra.c    1.28 2/13/95 */
/* tierra.c 30-3-98 main module of Tierra Simulator */
/* Tierra Simulator V5.0: Copyright (c) 1991 - 1998 */
/* Tom Ray & Virtual Life */
/* MemProf labels: #00XX, in use: 0001-0002 */
/* FEError labels: #00XX, in use: 0001-0002,0005-0011 */

#include "license.h"
#include "tierra.h"

#define EXTERN
#include "globals.h"
#ifdef TIEAUDIO
#include "tieaudsrv.h"
#endif /* TIEAUDIO */
#undef   EXTERN

static void Deconstruct (int32_t di, int32_t lip, int32_t cellstrt,
    int32_t threadid, Dem *celldem);
static void GenName (int32_t  offset, char  *gbuf);
static void SaveSoup (void);

static time_t KbdMseSlpStrt (void);

#include "soup_in.h"
#ifdef TIEAUDIO
#include "tieaudsrvprm.h"
#endif /* TIEAUDIO */


#if defined(TIERRA)
static int16_t GetCurGene (void);
#endif /* defined(TIERRA) */

int32_t FindCell;
int32_t itime, mtime;

int t = 432432423;



/*
 * main - Tierra main program
 *
 * argc - number of arguments including program name
 * argv - pointer to array of argument string pointers
 *
 */
int main(int argc, char *argv[])
{   [[maybe_unused]] int errflag;


    errflag=0;
    errno=0;

#ifdef SIGBLOCK
    SetSigSet();
#endif /* SIGBLOCK */

    tiestrtme=tietime(NULL);
    CpuLoadLimitLstSlp=tiestrtme;


    initvar();
    GoBrkClr();
    SavBrkDat();


    FEStartup();

    ObsArgs(&argc, argv);    /* --observe[=PATH], observer.c */
    MsArgs(&argc, argv);     /* --soup=I --shm=NAME, multisoup.c */
    if (MsStart())
        exit(2);
    GetSoup(argc, argv);
    MsAgoraStart();          /* the agora's mirror, multisoup.c */
    if (argc > 2)
        FEMenu();
    if (ObsStart())
        exit(2);

    life();
    WriteSoup(1);
    if (hangup)
        FEMenu();


    FEExit(0);
    return 0;
}

/*
 * life - doles out time slices and death
 *
 */
void life(void)
{   /* the multiple of SaveFreq million work units saved last (SaveSoup);
     * a resumed run starts from where its checkpoint stands */
    int32_t savemark = ExpOn && SaveFreq ? ExpRunM() / SaveFreq : 0;

    /* a multi-soup run lasts a number of epochs, not "alive" */
    while(MsOn() ? !MsDone() : ((!alive)||(((AliveGen)&&(Generations<alive))||
        ((!AliveGen)&&(ExpRunM()<alive)))))
    {
        ObsTick();    /* observer.c: nothing unless --observe */
        MsTick();     /* multisoup.c: nothing unless --soup */
#ifdef TIEAUDIO
        /* a new audio client: signalled by SIGIO, or looked for every
         * AudConnProcFreq seconds; never inside the instruction loop */
        if (TieAudPending || (AudConnProcFreq &&
            time(NULL) - LastAudConnProc >= AudConnProcFreq))
        {   TieAudPending = 0;
            AcceptClient();
            LastAudConnProc = (int32_t)time(NULL);
        }
#endif /* TIEAUDIO */
        if (ObsQuit() && MsOn())      /* multi-soup: all stop together */
            MsRequestStop();
        if (MsDone() || (ObsQuit() && !MsOn()))
            break;
        if (KEYHIT())
            FEMenu();
        else
        {   if(TierraSleep)
                TieSleep(KbdMseSlpStrt, TierraSleep);
        }
            (*slicer)();
            ReapCheck();
            if(CpuLoadLimitSleepNow)
            {   tsleep(CpuLoadLimitSleepTime);
                CpuLoadLimitSleepNow=0;
                CpuLoadLimitLstSlp=tietime(NULL);
            }
            /* with an experiment, SaveFreq counts work units, as
             * "alive" does (SaveSoup) */
            if (ExpOn && SaveFreq && ExpRunM() / SaveFreq > savemark)
            {   savemark = ExpRunM() / SaveFreq;
                SaveSoup();
            }



    }
}


/*
 * TimeSlice - execute a given number of instructions for each cpu
 *             of the current creature
 *
 * size_slice - given number of instructions to be executed for each cpu
 *
 * Returns:
 */
void TimeSlice(int32_t size_slice)
{   int32_t c, di, newintrvl;
    int32_t stepcost;    /* ecology E: the largest cost of the step */

/*        USE FOR DEBUGGING PURPOSES  
    int8_t a = 0, b = 0;
         END FOR DEBUGGING PURPOSES */

    if (WorldOn)    /* world.c: the merit of the cell (world W) */
        size_slice = WorldSlice(size_slice);
    ce->c.ib += (int32_t)size_slice;
    for (is.ts = ce->c.ib; is.ts > 0;)  /* do each inst of the slice */
    {   CellHalt=0;
        stepcost = 0;
        /* do each cpu of the cell */
        for (c = ce->c.n - 1; c >= 0; c--)
        {   CpuHalt=0;
            ce->c.c = &(ce->c.ar[c]);
            ce->c.ac = c;

#ifdef EXECPROT
            if (PrivExec(ce, ce->c.c->ip))
            {
#endif /* EXECPROT */
                if (ce->c.c->slicexit ||
                    (ce->c.sy.sy && (ce->c.c->sy.G > -1) &&
                    (ce->c.sy.sy[ce->c.c->sy.G].sync && ce->c.c->sy.sync)))
                    continue;

/*  BEGIN FOR DEBUGGING PURPOSES
    if (debug && InstExe.m >= FindTimeM && InstExe.i >= FindTimeI)
        b++;
    END FOR DEBUGGING PURPOSES
 */

                newintrvl=0;
                if((ce->c.c->threadid)<0)
                {   (ce->c.c->threadid)=(ce->c.threadct)++;
                    newintrvl=1;
                }

                if((BrkTrapCondBuf.NewCpuI)>=0)
                {   if((ce->c.ar[BrkTrapCondBuf.NewCpuI].threadid)>=0)
                    {   BrkTrapCondBuf.curbrkdat.MicroCpuI=
                            ce->c.ar[BrkTrapCondBuf.NewCpuI].threadid;
                        BrkTrapCondBuf.NewCpuI=-1;
                    }
                }

                di = FetchDecode();

                if(ce->c.c->prvcallins)
                {   newintrvl=1;
                    (ce->c.c->curcallvlcell)++;
                    (ce->c.c->curcallvlthrd)++;
                }
                if(ce->c.c->prvretins)
                {   if((ce->c.c->curcallvlcell)>0)
                        (ce->c.c->curcallvlcell)--;
                    if((ce->c.c->curcallvlthrd)>0)
                    {   extcallvlintrvl(ce, ce->c.c);
                        (ce->c.c->curcallvlthrd)--;
                    }
                }

                if(ThrdAnaCollTst())
                {   /* thread code analysis memory allocation */
                    AllocThrdAnaCod(&(ce->cell_thrdanadat), is.oip);
                    if(newintrvl)
                        entcallvlintrvl();
                    CallLvlIntrvlDevChk();
                }
                is.crcalvlint=ce->c.c->cpu_crcalvlint;
                if(ce->c.c->prvcallins)
                    if(ce->c.c->prvcalltcmplen)
                        if((GeneBnker)&&(WatchTem))
                            GenExTemp(ce->c.c->prvcalltcmpstr,
                                ce->c.c->prvcalltcmplen, 1, 1);

                (*id[di].execute)();

                Deconstruct((int32_t)di, is.oip, is.ocellmem.p,
                    is.othreadid, &is.odem);
                if (is.dib > stepcost)
                    stepcost = is.dib;

                /* Both thread analysis calls do nothing unless GeneBnker
                 * and ThreadAnalysis are on: ThrdAnaCollTst is 0 without
                 * side effects then, and ChkInclEvntList has none (Phase
                 * 3b, step 3). Tested per instruction: the menu can
                 * change either at run time. */
                if((!CellHalt)&&(!CpuHalt)&&(!TierraWait)&&
                    GeneBnker&&ThreadAnalysis)
                    AllocThrdAnaEvent(&(ce->cell_thrdanadat));


                if(CellHalt)
                    return;
                else
                {   if(!CpuHalt)
                        GenExExe(is.oip);
                    if(GeneBnker&&ThreadAnalysis)    /* step 3, see above */
                        ThrdAnaDatColl(0,0,is.oip);
                }


                if (CpuHalt)
                {   ce->d.inst += is.dib;
                    ce->d.repinst += is.dib;
                    continue;
                }
                if (TierraWait)
                     continue;
                IncrementIp();

/*              BEGIN FOR DEBUGGING PURPOSES
                if(debug&&InstExe.m>=FindTimeM&&InstExe.i>=FindTimeI)
                    a=b;
                a=++a-b;
                END FOR DEBUGGING PURPOSES */

                SystemWork();

#ifdef EXECPROT
            } /* if (PrivExec) */
            else
                IncrNPrIp();
#endif /* EXECPROT */
        }  /* do each cpu of the cell */

    /* TIEAUDIO: audio clients are accepted in life(), between slices */

        /* with ecology E the CPUs run in lockstep: the step costs the
         * largest cost any of them executed (docs/ecology-sketch.md,
         * section 5); with one CPU, or with no CPU executing, the cost
         * of the last instruction, as in V6.02 */
        if (EcoOn && stepcost > 0)
        {   ce->c.ib -= stepcost;
            is.ts -= stepcost;
        }
        else
        {   ce->c.ib -= is.dib;
            is.ts -= is.dib;
        }
        ce->d.instP++;
    }  /* do each inst of the slice */
}

/*
 * GenName - put name of gene of instruction at given cell
 *           offset in string buffer
 *
 * offset - given cell offset
 * gbuf   - pointer to gene name buffer
 */
/* size of the gene name buffers that GenName fills (gbuf[8] in callers) */
#define GENNAMSIZ 8
static void GenName(int32_t offset, char *gbuf)
{
/*  BEGIN: for 8313aaa
    if (0 <= offset && offset <= 31)
        tsnprintf(gbuf, GENNAMSIZ,"sel");
    else if (32 <= offset && offset <= 66)
        tsnprintf(gbuf, GENNAMSIZ,"int");
    else if (67 <= offset && offset <= 79)
        tsnprintf(gbuf, GENNAMSIZ,"repS");
    else if (80 <= offset && offset <= 108)
        tsnprintf(gbuf, GENNAMSIZ,"repL");
    else if (109 <= offset && offset <= 267)
        tsnprintf(gbuf, GENNAMSIZ,"int");
    else if (268 <= offset && offset <= 289)
        tsnprintf(gbuf, GENNAMSIZ,"copS");
    else if (290 <= offset && offset <= 301)
        tsnprintf(gbuf, GENNAMSIZ,"copL");
    else if (302 <= offset && offset <= 313)
        tsnprintf(gbuf, GENNAMSIZ,"int");
    else if (314 <= offset && offset <= 326)
        tsnprintf(gbuf, GENNAMSIZ,"dev");
    else if (327 <= offset && offset <= 747)
        tsnprintf(gbuf, GENNAMSIZ,"int");
    else if (748 <= offset && offset <= 750)
        tsnprintf(gbuf, GENNAMSIZ,"mig");
    else if (751 <= offset && offset <= 2923)
        tsnprintf(gbuf, GENNAMSIZ,"int");
    else if (2924 <= offset && offset <= 2924)
        tsnprintf(gbuf, GENNAMSIZ,"div");
    END: for 8313aaa  */

/*  BEGIN: for 0960aaa
    if (0 <= offset && offset <= 20)
        tsnprintf(gbuf, GENNAMSIZ,"sel");
    else if (21 <= offset && offset <= 38)
        tsnprintf(gbuf, GENNAMSIZ,"dif");
    else if (39 <= offset && offset <= 51)
        tsnprintf(gbuf, GENNAMSIZ,"repS");
    else if (52 <= offset && offset <= 94)
        tsnprintf(gbuf, GENNAMSIZ,"repL");
    else if (95 <= offset && offset <= 116)
        tsnprintf(gbuf, GENNAMSIZ,"copS");
    else if (117 <= offset && offset <= 128)
        tsnprintf(gbuf, GENNAMSIZ,"copL");
    else if (129 <= offset && offset <= 140)
        tsnprintf(gbuf, GENNAMSIZ,"copC");
    else if (141 <= offset && offset <= 154)
        tsnprintf(gbuf, GENNAMSIZ,"dev");
    else if (155 <= offset && offset <= 195)
        tsnprintf(gbuf, GENNAMSIZ,"senS");
    else if (196 <= offset && offset <= 212)
        tsnprintf(gbuf, GENNAMSIZ,"senC");
    else if (213 <= offset && offset <= 224)
        tsnprintf(gbuf, GENNAMSIZ,"senY");
    else if (225 <= offset && offset <= 276)
        tsnprintf(gbuf, GENNAMSIZ,"senA");
    else if (277 <= offset && offset <= 298)
        tsnprintf(gbuf, GENNAMSIZ,"senR");
    else if (299 <= offset && offset <= 319)
        tsnprintf(gbuf, GENNAMSIZ,"pad");
    else if (320 <= offset && offset <= 959)
        tsnprintf(gbuf, GENNAMSIZ,"dat");
  END: for 0960aaa  */
    tsnprintf(gbuf, GENNAMSIZ,"   ");
}

/*
 * Deconstruct - log the execution of selected instructions for tracked 
 *               threads, tracked cells, or all cells.
 *
 * di       = current instruction opcode
 * lip      = current execution address
 * cellstrt = current cell memory start
 * threadid = current thread id
 * celldem  = cell demographic structure before execution of current
 *            instruction
 *
 */
static void Deconstruct(int32_t di, int32_t lip, int32_t cellstrt, int32_t threadid,
    Dem *celldem)
{   int32_t offset, ooffset, loip, logtrace;
    int8_t  buf[100], gbuf[GENNAMSIZ], ogbuf[GENNAMSIZ], tgbuf[20];

    logtrace=0;
    if(DeconstructOn)
    {
        if(!(ce->c.c->fl.E))
        {   if(BrkTrapCondBuf.curbrkdat.MicroSlice)
            {   if(ce==BrkTrapCondBuf.curbrkdat.MicroSlice)
                {   if(BrkTrapCondBuf.curbrkdat.MicroCpuI>=0)
                    {   if(ce->c.c->threadid==BrkTrapCondBuf.
                            curbrkdat.MicroCpuI)
                            logtrace=1;
                    }
                    else
                        logtrace=1;
                }
            }
            else
                logtrace=1;
        }
        if(logtrace)
        {   loip = is.oip;
            if (lip == loip)
            {   lip += is.iip;
                lip = ad(lip);
            }
            offset = lip - cellstrt;
            GenName(offset, (char *)(&(gbuf[0])));
            ooffset = loip - cellstrt;
            GenName(ooffset, (char *)(&(ogbuf[0])));
            if ((id[di].mnid == MN_call) ||
                (id[di].mnid == MN_csync) ||
                (id[di].mnid == MN_divide) ||
                (id[di].mnid == MN_getipp) ||
                (id[di].mnid == MN_getippf) ||
                (id[di].mnid == MN_halt) ||
                (id[di].mnid == MN_ifgrtr) ||
                (id[di].mnid == MN_mal) ||
                (id[di].mnid == MN_movdi4) ||
                (id[di].mnid == MN_offAACD) ||
                (id[di].mnid == MN_offBBCD) ||
                (id[di].mnid == MN_ret) ||
                (id[di].mnid == MN_split) ||
                (id[di].mnid == MN_surf) ||
                (id[di].mnid == MN_surff) ||
                strcmp((const char *)gbuf,(const char *)ogbuf))
            {   if (strcmp((const char *)gbuf,(const char *)ogbuf)&&
                    (id[di].mnid != MN_halt))
                    tsnprintf((char *)(&(tgbuf[0])), TARRAYSIZE(tgbuf),
                        " -> %d %s\n", offset, &(gbuf[0]));
                else
                    tsnprintf((char *)(&(tgbuf[0])), TARRAYSIZE(tgbuf),"\n");
                tsnprintf((char *)(&(buf[0])), TARRAYSIZE(buf),
                    "%-7s %7d %7d %5hd %5hd %7d %7d %10d %5s %5s",
                    id[di].mn, ooffset, threadid, is.oac,
                    is.oncpu, celldem->inst, celldem->instP,
                    celldem->RanID, ogbuf, tgbuf);
                tfprintf(sgfile,(char *)(&(buf[0])));
            }
        }
    }
}

/*
 * FetchDecode - prepare to execute next instruction
 */
int32_t FetchDecode(void)
{   int32_t di;
    Pcells cp;

    is.eins = &soup[ce->c.c->ip];
    di = *(is.eins);
    if (di < 0 || di >= InstNum)    /* only then does % change it */
    {   di %= InstNum;
        if (di < 0)
            di = -di;
    }
    is.oncpu = ce->c.n;
    is.oac = ce->c.ac;
    is.oip = ce->c.c->ip;
    is.cipofst = ce->c.c->ip-ce->mm.p;
    is.hipofsttype=(uint8_t)WhoIs(&cp, ce->c.c->ip, &(is.hipofst));
    is.othreadid = ce->c.c->threadid;
    ce->c.c->prvgene=ce->c.c->curgene;
    ce->c.c->curgene=GetCurGene();

    ce->c.c->prvcallins=ce->c.c->callins;
    ce->c.c->callins=0;

    ce->c.c->prvcalltcmpstr=ce->c.c->calltcmpstr;
    ce->c.c->calltcmpstr=-1;

    ce->c.c->prvcalltcmplen=ce->c.c->calltcmplen;
    ce->c.c->calltcmplen=0;

    ce->c.c->prvretins=ce->c.c->retins;
    ce->c.c->retins=0;

    is.oextrk=0;

    is.odem=ce->d;
    is.odstoffsettype=0;
    is.odstoffset=0;
    is.oi32a=0;
    is.oport=0;
    is.divide=0;

    is.ocellmem=ce->mm;

    ce->c.d = id + di;
    is.pdi = is.di;
    is.di = di;
    is.dmod=is.dran=0;
    (*id[di].decode) ();
    is.dib = (uint8_t)(id[di].cyc);
    if (EcoArtifacts && EcoArtFree(is.oip))
        is.dib = 0;     /* shared code at a discount (ED38, ecology.c) */

#ifdef MICRO
    if (MC_step > -1L)
    {
        Micro_Spy(ce);
    }
#endif
    TierraWait = 0;
    return di;
}

/*
 * IncrementIp - increment current instruction pointer for current cpu
 */
void IncrementIp(void)
{   ce->c.c->ip += is.iip;
    ce->c.c->ip = ad(ce->c.c->ip);
}

/*
 * IncrNPrIp - increment current instruction pointer for current cpu
 *             if cell does not have execution privilege
 */
void IncrNPrIp(void)
{   ce->c.c->ip += 1;
    ce->c.c->ip = ad(ce->c.c->ip);
}

/*
 * SaveSoup - the periodic save of SaveFreq: soup_out, core_out and the
 *            genebank, then, with SavRenewMem, the dynamic memory read
 *            back. Without an experiment it is taken when InstExe.m
 *            reaches a multiple of SaveFreq (SystemWork); with one, when
 *            ExpWork crosses a multiple of SaveFreq million at the end of
 *            a slice (life), where a run whose "alive" counts work units
 *            stops (X3): a stopped and resumed run then saves at the
 *            uninterrupted run's point (gate GSR, step E6)
 */
static void SaveSoup(void)
{   CellInd htis, mtis = { 0 };  /* mtis: set and used only with MicroSlice */

    WriteSoup(0);
    if (SavRenewMem)
    {   htis.a = ce->q.htis.a;
        htis.i = ce->q.htis.i;
        if(BrkTrapCondBuf.curbrkdat.MicroSlice)
        {   mtis.a=BrkTrapCondBuf.curbrkdat.MicroSlice->q.htis.a;
            mtis.i=BrkTrapCondBuf.curbrkdat.MicroSlice->q.htis.i;
        }
        FreeDynMem();
#ifdef MEM_PROF
        MemStatCleanUp();
#endif /* MEM_PROF */
        ReadDynMem();
        ReadGeneBank();
        ce = &cells[htis.a][htis.i];
        if(BrkTrapCondBuf.curbrkdat.MicroSlice)
            BrkTrapCondBuf.curbrkdat.MicroSlice=
                &cells[mtis.a][mtis.i];
    }
}

/*
 * SystemWork - post instruction execution processing
 *
 */
void SystemWork(void)
{   ce->d.inst += is.dib;
    ce->d.repinst += is.dib;
    ExpWork += is.dib;    /* work units (experiment.c, X3) */
    is.iip = 1;
    if (ce->c.c->fl.E)
    {   ce->d.flags++;
        if (EcoOn)
            EcoUpRpr(ce);       /* the colony's entry (ecology E) */
        else if (!(ce->d.dm))
            UpRprIf(ce);
    }
    if (EcoArtifacts)
        EcoUse(ce->c.c->ip, is.oip);    /* entering an artifact (E) */
    if (RateMut && ++CountMutRate >= RateMut)
    {   mutate();
        TotMut++;
        CountMutRate = tlrand() % RateMut;
    }
    if (isolate)
        extract(cells[extr.a][extr.i].d.gen.size, 0,
            cells[extr.a][extr.i].d.gi, 0);



    InstExe.i++;
    if (InstExe.i > 999999L)
    {   InstExe.i %= 1000000L;
        InstExe.m++;
        /* In a multi-soup run a soup does not stop on its own: the
         * others would wait for it at the barrier, and an empty or
         * sterile soup can be recolonized (multisoup.c). */
        if (DropDead && (InstExe.m > LastDiv.m + DropDead) && !MsOn())
            FEError(-6, EXIT, NOWRITE,
                "Tierra SystemWork() soup has died");
        if ((MinSpeed>=0)&&(Speed<MinSpeed)&&!MsOn())
            FEError(-5, EXIT, NOWRITE, "Speed too slow");
        if (SaveFreq && !ExpOn && !(InstExe.m % SaveFreq))
            SaveSoup();
        stats();
        plan();
        if(TierraSleep>0)
        {   if((tietime(NULL)-CpuLoadLimitLstSlp)>
                CpuLoadLimitRunTime)
                CpuLoadLimitSleepNow=1;
        }
    }
}

/*
 * ReapCheck - trigger disturbance at the appropriate time
 *
 */

void ReapCheck(void)
{   int32_t i, t, dtime;
    Event result;

    if (DistFreq < -.00001 || !reaped || (!DistNext.m && !DistNext.i))
        return;
    dtime = SubEvent(&InstExe, &DistNext, &result);
    if (dtime > 0)
    {   Disturb = InstExe;
        DistNext.m = DistNext.i = 0L;
        t = (int32_t) (DistProp * (float) NumCells);
        while (t >= NumCells - NumCellsMin)
            t--;
        for (i = 0; i < t; i++)
            reaper(0, -1, REAP_DISTURB);
    }
}


/*
 * reaper - decide which cell in reaper queue to kill and kill it.
 *
 * ex - 0        = no creature executing now
 *      non-zero = creature is executing now
 * sad           = suggested address for reaping
 * extrmcod      = cell termination code for mtad_extrnterm
 *
 * returns: 0 - reaping done
 *          1 - no reaping done, suitable cell could not be located
 *
 */
int32_t reaper(
    int32_t ex, /* is a creature executing now ? */
    int32_t sad, /* suggested address for reaping */
    int32_t extrmcod) /* cell term code for mtad_extrnterm */
{   Pcells cr=NULL;             /* cell to be reaped */
    Event result;
    int32_t reap_range, i, j, ll, ul, goon, rtime, found = 0;
    /* ecology E: the queue holds one entry per colony (EcoReapLen) */
    int32_t len = EcoOn ? EcoReapLen() : NumCells;

    if (NumCells <= NumCellsMin)
        return 1;
    /* try to find a cell within MalReapTol of sad */
    if (MalReapTol && (sad >= 0 && sad < SoupSize))
    {   cr = TopReap;
        i = 1;
        goon = 1;
        ll = sad - MalLimit;
        ul = sad + MalLimit + 1;
        while (goon)
        {   goon = 0;
            if (ex && (EcoOn ? EcoEntry(ce) == cr : cr == ce))
                goon = 1;
            if (EcoOn)
            {   if (!EcoNear(cr, ll, ul))
                    goon = 1;
            }
            else if (cr->md.s)
            {   if ((((cr->mm.p + cr->mm.s) < ll) || (cr->mm.p > ul))
                    && (((cr->md.p + cr->md.s) < ll) || (cr->md.p > ul)))
                    goon = 1;
            }
            else
            {   if (((cr->mm.p + cr->mm.s) < ll)
                    || (cr->mm.p > ul))
                    goon = 1;
            }
            if (goon)
            {   cr = &cells[cr->q.n_reap.a][cr->q.n_reap.i];
                i++;
            }
            if (i > len || (!cr)
                || ((cr->q.htis.a == 0) && (cr->q.htis.i < 2)))
                break;
            if (!goon)
            {   found = 1;
                break;
            }
        }
    }
    /* This is default: if we didn't locate a cell using the above, then: */
    if (!found)
    {   reap_range = (int32_t)(ReapRndProp * len);
        if (reap_range < 2)
            cr = TopReap;
        else
            /* pick rnd cell in top reap_range */
        {   j = tlrand() % reap_range;
            for (cr = TopReap, i = 0; i < j; i++)
            {   cr = &cells[cr->q.n_reap.a][cr->q.n_reap.i];
#ifdef ERRORTIE
                if ((!cr) || ((cr->q.htis.a == 0) && (cr->q.htis.i < 2)))
                    FEError(-7, EXIT, WRITE,
                        "Tierra reaper() error, queues corrupted!");
#endif /* ERRORTIE */
            }
        }
    }
    /* now we have found the cell to reap, it is cr */
    if (ex && (EcoOn ? EcoEntry(ce) == cr : cr == ce))
    {   /* if cr is executing now (with E: holds ce), and it is not the
         * last entry, we will reap the next entry */
        if (len != 1)
            cr=(cr==TopReap)?(&(cells[cr->q.n_reap.a][cr->q.n_reap.i])):
                (&(cells[cr->q.p_reap.a][cr->q.p_reap.i]));
        else if (EcoOn)
            return 1;   /* ecology E: the soup is one colony, ce's; reaping
                           it would kill ce in its own instruction (mal
                           then gave a block to a dead cell, and the
                           block was lost) */
    }
    if (cr->mm.s) /* if cr is a cell, we call ReapCell() */
    {   if (ex && DistFreq > -.00001 && !DistNext.m && !DistNext.i)
        {   rtime = SubEvent(&InstExe, &Disturb, &result);
            rtime = (int32_t) (DistFreq * (float) rtime);
            DistNext = Disturb = InstExe;
            DistNext.m += rtime / 1000000L;
            DistNext.i += rtime % 1000000L;
            DistNext.m += DistNext.i / 1000000L;
            DistNext.i %= 1000000L;
        }
/*      if (NumCells == 1)
            FEError(-8, EXIT, WRITE,
                "Tierra reaper() error 0, attempt to reap last creature");
 */
        ReapCell(cr, extrmcod);
        return 0;
    }
    else
        return 1;
}


/*
 * ReapCell - kill the given cell
 *
 * cr - cell to be killed
 * extrmcod      = cell termination code for mtad_extrnterm
 *
 */
void ReapCell(Pcells cr, int32_t extrmcod)
{   Pcells nc;                  /* daughter of cell to be reaped */

#ifdef ERRORTIE
    if (!cr->ld || !NumCells || (!cr->mm.s && !cr->md.s))
        FEError(-9, EXIT, WRITE,
            "Tierra ReapCell() error 1, attempt to reap non-existant cell");
#endif /* ERRORTIE */
    /* ecology E: an artifact is reaped apart; a cell of a colony of two
     * or more dies with its colony */
    if (EcoArtifacts && EcoReapArtifact(cr))
        return;
    if (EcoColonies && EcoReapColony(cr, extrmcod))
        return;
    extcelcallvlintrvl(cr);
    cr->cell_thrdanadat.mtad_base.btad_extrnterm=extrmcod;
    cr->cell_thrdanadat.mtad_base.btad_termInstP=cr->d.instP;
    if(((cr->d.gi)>=0)&&((cr->d.gen.size)>0)&&
        (ThrdAnaCollDone(cr, 1, 0)))
            ThrdAnaDatSave(cr);
    if (cr->mm.s)
    {
#ifdef ERRORTIE
        if (cr->mm.p < 0 || cr->mm.p >= SoupSize)
            FEError(-10, EXIT, WRITE,
"Tierra ReapCell() error 2: attemp to deallocate mother memory not in soup");
#endif /* ERRORTIE */
        MemDealloc(cr->mm.p, cr->mm.s);
        InitDeadMem(cr->mm.p, cr->mm.s, DeadMemInit);
    }

#ifdef EXEINSTSIZTIMSLC
    FreeCellGenBits(cr);
#endif /* EXEINSTSIZTIMSLC */

    if (cr->md.s && (cr->md.p > -1)) /* cleanup daughter, if there is one */
    {
#ifdef ERRORTIE
        if (cr->md.p < 0 || cr->md.p >= SoupSize)
            FEError(-11, EXIT, WRITE,
"Tierra ReapCell() error 3: attemp to deallocate daughter memory not in soup");
#endif /* ERRORTIE */
        if (cr->d.ne.a != cr->q.htis.a || cr->d.ne.i != cr->q.htis.i)
            /* cleanup daughter cpu */
        {   nc = &cells[cr->d.ne.a][cr->d.ne.i];
            if (nc->d.is)  /* cleanup daughter instruction pointer */
                RmvFrmSlicer(nc);
            NumCells--;  /* daughter cell */
            InitCell(nc->q.htis.a, nc->q.htis.i, nc);
        }
        MemDealloc(cr->md.p, cr->md.s);
        InitDeadMem(cr->md.p, cr->md.s, DeadMemInit);
    }
    if (cr == ce) /* if the cell to be killed is the currently active cell */
    {   is.ts = 0;  /* get mom out of the queues */
        DecrSliceQueue();
        CellHalt=1;
    }
    RmvFrmSlicer(cr);
    if (!EcoColonies || !EcoMember(cr))   /* a member has no entry */
        RmvFrmReaper(cr);
    ReapBookeep(cr);  /* does InitCell(ci); and NumCells-- */
}


/*
 * KbdMseSlpStrt - return time of last keyboard/mouse access
 */
static time_t KbdMseSlpStrt(void)
{
    struct stat devacc;
    tstat("/dev/kbd", &devacc);
    return devacc.st_atime;
}


#if defined (TIERRA)
/*
 * GetCurGene - get gene index for current instruction
 */
static int16_t GetCurGene(void)
{   int16_t curgene=-1;
    int32_t gensize=ce->d.gen.size;
    int16_t *genelkup;
    int32_t mgp=ce->d.mg.p;
    int32_t mgs=ce->d.mg.s;
    
    if(!(is.hipofsttype))
        if(((is.hipofst)>=mgp)&&((is.hipofst)<(mgp+mgs)))
            if(GeneBnker)
            {   genelkup=sl[gensize]->genelkup;
                if(genelkup)
                    curgene=genelkup[is.hipofst];
            }
    return curgene;
}

#ifdef SIGBLOCK
/**********************************************************************
 * TieSigIO - SIGIO interrupt signal handler
 **********************************************************************/
void TieSigIO(int sig)
{   (void)sig;
#ifdef TIEAUDIO
    TieAudPending = 1;    /* life() accepts: a handler touches nothing else */
#endif /* TIEAUDIO */
}
#endif /* SIGBLOCK */
#endif /* TIERRA */
