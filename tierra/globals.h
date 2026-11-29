/* @(#)globals.h 1.27 1/30/95 */
/* globals.h 30-3-98 Artificial Life simulator */
/* Tierra Simulator V5.0: Copyright (c) 1991 - 1998 */
/*  Tom Ray & Virtual Life */

/*
 * sccsid: @(#)globals.h 1.38    12/8/91
 */

#ifndef LEXTERN_H
#define LEXTERN_H

#ifndef EXTERN
#define EXTERN extern
#endif

#include "license.h"



#ifdef TIERRA
extern int32_t alive;          /* run simulator alive * 1,000,000 instructions */
extern int32_t AliveGen;       /* 0=alive in InstExe.m, 1=alive in generations */
EXTERN double Generations; /* elapsed generations (AvgPop/TimeBirth-Death) */
extern int32_t TierraSleep; /* sleep (sec) if key or mouse det 0 - no sleep */
                         /* for Win32 - if > 0 sleep on signal */
extern int32_t SpeedUpdate; /* freq, in seconds, of updating calc of speed */
EXTERN int32_t TierraClock;    /* clock time at last plan() */
EXTERN int32_t LastSpeedUpdate; /* time of last Speed update */
EXTERN Pcells ce;     /* cell that is currently active, formerly ThisSlice */
EXTERN int8_t CellHalt;        /* the currently active cell has halted */
EXTERN int8_t CpuHalt;         /* the currently active cpu has halted */
EXTERN BrkTrapCond BrkTrapCondBuf;
extern int32_t WatchExe; /* mark executed instructions in genome in genebank */
extern int32_t WatchMov; /* set mov bits in genome in genebank */
extern int32_t WatchTem; /* set template bits in genome in genebank */
extern InstDef idt[];
EXTERN int8_t TierraWait;

EXTERN int32_t CpuLoadLimitSleepNow;  /* cpu load limit sleep flag */
EXTERN int32_t CpuLoadLimitLstSlp; /* time of last cpu load limit sleep */
EXTERN int32_t CpuLoadLimitRunTime;
EXTERN int32_t CpuLoadLimitSleepTime;
extern double CpuLoadLimitProp; /* portion of CpuLoadLimitPeriod to run */
extern int32_t CpuLoadLimitPeriod; /* millisec, 0 - no cpu load limit */
extern int32_t M_tvWait_sec;   /* time out for select in OV mode (sec.) */
extern int32_t M_OV_threshold; /* Threshold for time out in OV mode */


#ifdef MICRO
EXTERN int32_t MC_step;
EXTERN int32_t soupviewstrt;
EXTERN int8_t dbgdisptype;
EXTERN GlIndex rcnttardy; /* most recent thrd analysis data ready at brk */
#endif /* MICRO */

EXTERN int32_t histostrtidx;
EXTERN int32_t histoentcnt;
EXTERN int32_t histodsplnct;


#ifdef MEM_PROF
EXTERN MemProfStat MemStat; /* structure for memory profile statistics */
#endif /* MEM_PROF */

extern int32_t ThrdAnaMaxFec;     /* fecundity required to stop thread    */
                               /* analysis data collection for cell    */
                               /* <  0 = any value of fecundity > 1    */
                               /* =  0 = stop after fecundity =        */
                               /*        FecundityAvg                  */
                               /* >  0 = stop at this number of        */
                               /*        children                      */

extern int32_t ThrdAnaStop;       /* condition required to stop thread    */
                               /* analysis data collection for cell    */
                               /* 0 = stop if fecundity conditions are */
                               /*     met                              */
                               /* 1 = stop on cell death of specified  */
                               /*     cause if fecundity conditions    */
                               /*     are met                          */
                               /* 2 = stop on cell migration if        */
                               /*     fecundity conditions are met     */
                               /* 3 = stop on remote divide if         */
                               /*     fecundity conditions are met     */
                               /* 4 = stop on local divide if          */
                               /*     fecundity conditions are met     */
                               /* 5 = stop on completed life cycle     */

extern int32_t ThrdAnaTrmCode;    /* specific cause of death at which to */
                               /* indicate thread analysis data ready */
                               /* 0 = any cause of death              */
                               /* ex. see REAP_LAZY                   */

extern int32_t ThrdAnaPartSave;   /* (cell death before criteria are met) */
                               /* == 0 no partial save                 */
                               /* != 0 partial save                    */

extern int32_t GenPerDivMut;
EXTERN int32_t TotDivMut;
extern int32_t GenPerCroInsSamSiz;
EXTERN int32_t TotCroInsSamSiz;
extern int32_t GenPerInsIns;
EXTERN int32_t TotInsIns;
extern int32_t GenPerDelIns;
EXTERN int32_t TotDelIns;
extern int32_t GenPerCroIns;
EXTERN int32_t TotCroIns;
extern int32_t GenPerDelSeg;
EXTERN int32_t TotDelSeg;
extern int32_t GenPerInsSeg;
EXTERN int32_t TotInsSeg;
extern int32_t GenPerCroSeg;
EXTERN int32_t TotCroSeg;
extern int32_t GenPerFlaw;   /* generations per flaw */
EXTERN int32_t RateFlaw;     /* frequency of flaws */
EXTERN int32_t TotFlaw;      /* total number of flaws in this run */
EXTERN int32_t CountFlaw;   /* counter for flaw random number */
extern int32_t GenPerMovMut; /* generations per move mutation */
EXTERN int32_t TotMovMut;    /* total number of move mutations in this run */
EXTERN int32_t CountMovMut;
EXTERN int32_t RateMovMut;   /* 1 / frequency of mutations per mov event */
extern int32_t GenPerBkgMut; /* generations per background mutation */
EXTERN int32_t TotMut;   /* total number of background mutations in this run */
EXTERN int32_t CountMutRate;
EXTERN int32_t RateMut;      /* number of instructions per mutations */
extern float MutBitProp; /* proportion of mutations that are bit flips */
extern int32_t MateSizeEp;    /* used with CroInsSamSiz genetic operator */
EXTERN int32_t EjectToSelf;   /* count of ejections to self node per million */
EXTERN int32_t FEEjectToSelf; /* count of ejections to self node per million */
EXTERN int32_t DeathNum;       /* count of deaths per million instruction */
EXTERN int32_t FEDeathNum;     /* count of deaths per million instruction */
EXTERN int32_t BirthNum;       /* count of births, includes injections */
EXTERN int32_t FEBirthNum;     /* count of births, includes injections */
extern int32_t LazyTol;        /* tolerance for non-reproductive cells */
EXTERN int32_t AgeSum;         /* sum of cr->d.inst at death per million */
EXTERN int32_t FecunditySum;   /* sum of cr->d.fecundity at death per million */
EXTERN double RepInstEff;   /* average (ce->d.repinst / size) per million */
EXTERN double RepInstEffSum;/* sum of (ce->d.repinst / size) per million */
EXTERN int32_t RepInst;        /* average instructions per reproduction */
EXTERN int32_t RepInstSum;     /* sum of ce->d.repinst per million */
EXTERN int32_t RepNum;         /* number of replications per million */
EXTERN TmpList tmpl;        /* list of .tmp files */
EXTERN indx_t GIndx;        /* global index structure */
EXTERN FILE *oufr;
EXTERN FILE *sgfile;
EXTERN HpInst soup;
EXTERN int32_t FESpeed;        /* seconds elapsed in last million */
EXTERN int32_t BitBucket;      /* place to dump return values */
EXTERN int32_t AverageSize;    /* average size of cells in soup */
EXTERN Pcells BottomDummy;  /* dummy cell at bottom of reaper queue */
EXTERN Pcells BottomReap; /* index of cell bottom reaper queue, last to die */
EXTERN int32_t BrkupCou;       /* count of output files break.n */
EXTERN int32_t BrkupCum;       /* cumulative count of bytes output to break.n */
extern int32_t BrkupSiz;       /* size of output files break.n in K */
EXTERN int8_t SmplNam[120]; /* pathname of sample extracted on */
EXTERN int32_t pos;         /* file pointer for position in break.X files */
EXTERN int32_t CelArSiz;    /* size of each cells array */
EXTERN int32_t CellsSize;   /* number of allocated elements in cells array */
EXTERN int32_t CountJmpSou; /* counter for source track jumping */
extern int32_t CumGeneBnk;  /* Use cumulative gene files, or overwrite */
extern int32_t debug;       /* output info to screen for debugging */
EXTERN int32_t debug_switch;
extern int32_t DiskOut;     /* 0 = no output to disk, 1 = output to disk */
EXTERN Event Disturb;    /* time of disturbance */
extern float DistFreq; /* freq. of disturbance, in multiples of recovery t */
extern Event DistNext;   /* time of next disturbance */
extern float DistProp;   /* proportion of cells killed in each disturbance */
extern int32_t DivSameSiz;  /* 0 = off, 1 = daughter cell must be same size */
extern int32_t DivSameGen;  /* 0 = off, 1 = daught cell must be same genotype */
extern int32_t DropDead;   /* millions instruction since last divide till dead */
extern int32_t MinSpeed;   /* minimum speed to continue run */
extern int32_t EjectRate;   /* which cells are randomly ejected from soup */
EXTERN CellInd extr;     /* which cell to isolate */
EXTERN int8_t ExtrG[20];    /* last geno extracted */
EXTERN int32_t ExtractCount;
EXTERN int32_t FirstOutDisk;
EXTERN int32_t FreeBlocks;  /* number of free blocks of memory */
extern int32_t DiskBank;    /* turn disk-genebanker on and off */
extern int32_t FindTimeM; /* set trap at certain InstExe, for debugging */
extern int32_t FindTimeI; /* set trap at certain InstExe, for debugging */
extern int32_t GeneBnkerOvrd;
extern int32_t DeconstructOn; /* instruction trace log switch 0=off, 1=on */
EXTERN int32_t TGeneBnker;  /* 0 = don't keep track genotyes, 1 = keep track */
EXTERN int32_t GeneBnkUsage;  /* count of gene bank users. */
EXTERN double AvgPop;      /* average population over the last million */
EXTERN int8_t **GenInList;    /* pointers to soup_in genome names */
EXTERN int8_t *GenInBuf;      /* buffer containing soup_in genome names */
EXTERN int8_t GoDown;      /* flag to bring system down to defragment memory */
EXTERN HistType *Hist;    /* pointer to struct for histograms */
EXTERN int32_t HistSize;     /* Num of elements alloced in Hist */
EXTERN int32_t HistAlocSiz;  /* allocated size of Hist array, in bytes */
EXTERN float HistNStars;  /* ratio of counts to stars */
EXTERN int32_t HistPrint; /* boolean to tell us weather to print hists, to log */
extern int8_t IMapFile[80];  /* inst map filename, default.map is assumed */
EXTERN int8_t IMode;         /* info display (plan,histo_size,histo_geno etc) */
EXTERN PInst is;           /* struct for passing info between parse & execute */
EXTERN int32_t isolate;       /* isolate the genome of the cell extr */
extern float JmpSouTra;    /* source track switches per average size */
extern float JumpTrackProb;/* prob of switching track during a jump of IP */
EXTERN Event LastDiv;      /* instructions executed at last divide */
extern int32_t ThreadAnalysis;
extern int32_t SplitTissueAna;
extern int32_t SouUpdTrk;
EXTERN int32_t ThrdAnaTimeLastOn;  /* time thread analysis was last turned on */
extern int32_t DeadMemInit;     /* 0 = no change */
                             /* 1 = zero      */
                             /* 2 = randomize */
EXTERN int32_t Max_hits;      /* cardinality of most populous size class */
extern int32_t MaxCpuPerCell; /* maximum number of CPUs allowed per cell */
extern int32_t MaxFreeBlocks; /* number allocated elements in FreeMemry array */
extern int32_t MaxIOBufSiz;   /* maximum size of IOS buffer */
extern float MaxMalMult;   /* multiple of cell size allowed for mal() */
extern int32_t MaxPutBufSiz;  /* maximum size for put IO buffer */
extern int32_t MaxGetBufSiz;  /* maximum size for get IO buffer */
extern int32_t MaxSigBufSiz;  /* maximum size for signals buffer */
EXTERN int32_t MaxPop;        /* maximum population of any genotype in soup/GB */
EXTERN int32_t MaxMemry;   /* maximum memory usage of any genotype in soup/GB */
EXTERN Genotype MaxGenPop; /* genotype with maximum population in soup/GB */
EXTERN Genotype MaxGenMem; /* genotype with maximum memory usage in soup/GB */
extern int32_t MemModeFree;   /* unix chmod for when mem is dealloced,  */
extern int32_t MemModeMine;  /* unix chmod for when mem is owned by a creature */
extern int32_t MemModeProt;  /* chmod when mem is owned by another creature */
extern int32_t MalMode;    /* 0= first fit, 1= better fit, 2= random preference,
3= near mother's address, 4= near dx address, 5= near top of stack address */
extern int32_t MalReapTol; /* 1 = reap oldest creature within MalTol */
extern int32_t MalSamSiz;  /* force memory alloc to be same size as parent */
extern int32_t MalTol;     /* multiple of avgsize to search for free block */
EXTERN int32_t MalLimit;    /* search limit for memory allocation */
extern int32_t MinCellSize; /* minimum cell size */
extern int32_t MinGenMemSiz; /* minimum size for genetic memory of cells */
extern int32_t MinTemplSize; /* minimum template size */
extern float MovPropThrDiv;/* min proportion of daught cell filled by mov */
EXTERN int32_t NumCelAr;      /* number of cells arrays */
extern int32_t NumCellsMin; /* minimum # cells allowed (after inoculation) */
EXTERN int32_t NumGenDG;    /* present # of permanent genotypes saved to disk */
EXTERN int32_t NumGenotypes; /* # of genotypes of adult cells extant in soup */
EXTERN int32_t NumSizes;     /* # of sizes of adult cells extant in soup */
EXTERN int32_t PhotonSize;   /* number of instructions in photon */
extern int32_t PhotonWidth;  /* amount by which photons slide to determine fit */
EXTERN int32_t RateJmpSou;
EXTERN int32_t reaped;    /* 0 = reaper has not killed, 1 = reaper has killed */
extern float ReapRndProp; /* rnd prop of top of reaper Q to reap from */
extern int32_t SaveFreq;     /* frequency of saving core_out, soup_out and list */
extern int32_t SavRenewMem;  /* free & renew dynamic memory after save to disk */
extern int32_t seed;        /* seed for random number generator */
extern int32_t SizDepSlice; /* 0 = slice constant, 1 = slice size dependent */
EXTERN int32_t siz_sl;      /* allocated size of *sl array */
extern int32_t SliceSize;   /* number of instructions executed in each slice */
extern int32_t SliceStyle;  /* select style of allocating slice size */
EXTERN int32_t SoupBot;    /* index FreeMemry struct for bottom of soup memory */
EXTERN int32_t SoupTop;    /* index of FreeMemry struct for top of soup memory */
EXTERN Event TimeStats; /* time of last calculation of stats */
EXTERN int32_t TimeGenIndiv; /* cpu cycles per replication, on average */
EXTERN double TimePop;    /* sum of ttime * NumCells for each million */
EXTERN Pcells TopDummy;   /* dummy cell at top of reaper queue */
EXTERN Pcells TopReap;    /* cell at top reaper queue, next to die */
extern int8_t PhotonWord[80];   /* alphabetic representation of photon */
EXTERN Instruction PhotonInst[80];/* instructional representation of photon */
EXTERN int32_t FreeMemCurrent; /* current amount of free memory in soup */
extern float SearchLimit;   /* limit on search, as multiple of average size */
extern int32_t AbsSearchLimit;   /* absolute limit on search */
EXTERN int32_t Search_limit; /* limit how far address instructions will search */
extern float PutLimit;      /* distance for intercellular communication */
EXTERN int32_t Put_limit;      /* limit on intercellular communications distance */
extern int32_t StrictIP; /* 1 = IP must be valid, 0 = IP mapped by Hamming dist */
extern int32_t MinSoupSize; /* maximum soup size */
extern int32_t MaxSoupSize; /* minimum soup size */
EXTERN Pcells Fp cells;  /* cells array */
EXTERN SList **sl;       /* list of size classes for genebanker */
EXTERN Pmf FreeMemry;    /* free memory array */
extern double PhotonPow; /* power for photon match slice size */
extern double SlicePow;  /* power for size dependent slice */
extern int32_t SavMinNum;   /* minimum number of individuals to save genotype */
extern float SavThrMem;  /* thresh memory prop. to save genotype */
extern float SavThrPop;  /* thresh population prop. to save genotype */
extern float SlicFixFrac; /* fixed fraction of slice size */
extern float SlicRanFrac; /* random fraction of slice size */
EXTERN LastOut lo;        /* last data output to disk */
EXTERN void (*slicer) (void);
EXTERN int32_t EffDaught;
EXTERN int32_t HistSortOrder;

#if OPSYS == MACTIE
EXTERN MenuHandle appleMenu;
#endif /* OPSYS == MACTIE */
extern int32_t InstExeUpdFreq;
EXTERN int32_t InstExeUpdNow;
extern uint16_t MonPort;            /* Port Number of Network Monitor */
extern uint16_t MigrCtrlPort;       /* Port Number for Beagle short connection */
#endif /* TIERRA */

#ifdef TIERRA
EXTERN VarQuer vqu;         /* structure for variable query */
extern int8_t GenebankPath[80]; /* path for genebank */
extern int32_t new_soup;      /* 0 = processed soup core, 1 = new soup core */
extern int32_t TierraLog;     /* boolean for FE logging */
extern int32_t TierraNice; /* Nice value for cpu */
EXTERN int8_t soup_fn[85];  /* place for soup_in filename */
EXTERN FILE *tfp_log;   /* file pointer for log */
EXTERN int32_t tielogpos;   /* file pointer for position in output log files */
EXTERN uint8_t MSG_X;
EXTERN uint8_t MSG_Y;
EXTERN uint8_t ERR_X;
EXTERN uint8_t ERR_Y;
EXTERN uint8_t PLN_X;
EXTERN uint8_t PLN_Y;
EXTERN uint8_t HLP_X;
EXTERN uint8_t HLP_Y;
EXTERN int32_t RandIx1, RandIx2, RandIx3;  /* for tsrand() */
EXTERN double TrandArray[98]; /* for trand() */
EXTERN time_t tiestrtme;   /* Tierra start time */
EXTERN int32_t AgeAvg;         /* average cr->d.inst at death per million */
EXTERN int32_t Speed;       /* difference in TierraClock time between plans() */
EXTERN double FecundityAvg; /* average cr->d.fecundity per million */
EXTERN int32_t fe_lines;    /* approx hight in chars of screen */
EXTERN int32_t fe_width;    /* approx width in chars of screen */
EXTERN int LINES;
EXTERN int COLS;
EXTERN int8_t FGSbuf[90];      /* buff for FEGetStr() */
EXTERN int8_t TC_Menu;     /* flag unix sigint, to do a menu */
EXTERN int32_t SoupSize;    /* size of soup memory, measured in instructions */

#ifdef SETENDIAN
EXTERN int32_t EndianType; /* 0-little, 1-big */
#endif /* SETENDIAN */

EXTERN int32_t FE_DV_Mode;
EXTERN Event InstExe;           /* counter of instructions executed */


#endif /* TIERRA */

#if defined(TIERRA)||defined(ARGTIE)
extern int32_t hangup;/* 0 = exit on error, 1 = hangup on error, for debugging */
extern double MinComSizRat; /* >= MinComSizRat : same narrow tissue */
extern double LifeCycFrct; /* taev_instP<= LifeCycFrct :     */
                           /* list gene as executed in       */
                           /* selected portion of life cycle */
#endif /* defined(TIERRA)||defined(ARGTIE) */

#if defined(TIERRA)||defined(ARGTIE)||\
    defined(GENALIGN)||defined(THREADTREE)\
    ||defined(PROBE)||defined(SOUPUPDTRC)
EXTERN int32_t ShadowUsed;     /* Shadow registers are being used */
EXTERN InstDef *id;
EXTERN IDRegs IDregs;       /* definitions of special registers */
EXTERN int32_t InstBitNum;   /* number of bits in instructions */
EXTERN int32_t Nop0;          /* instruct num corresponding to nop0 */
EXTERN int32_t Nop1;          /* instruct num corresponding to nop1 */
EXTERN int32_t NopS;          /* sum of nops */
#endif /* defined(TIERRA)||defined(ARGTIE)||
          defined(GENALIGN)||defined(THREADTREE)||
          defined(PROBE)||defined(SOUPUPDTRC) */

#if defined(TIERRA)||defined(ARGTIE)||\
    defined(GENALIGN)||defined(THREADTREE)||\
    defined(PROBE)||defined(SOUPUPDTRC)
EXTERN prec_enc_size prcencsize;
#endif /* defined(TIERRA)||defined(ARGTIE)||
          defined(GENALIGN)||defined(THREADTREE)||
          defined(PROBE)||defined(SOUPUPDTRC) */


#if defined(TIERRA)||defined(ARGTIE)||defined(PROBE)
extern int32_t GeneBnker;   /* 0 = don't keep track genotyes, 1 = keep track */
#endif /* defined(TIERRA)||defined(ARGTIE)||defined(PROBE) */

#if defined(TIERRA)||defined(ARGTIE)||defined(PROBE)
extern int32_t NumCells;    /* present number of cells in soup */
#endif /* defined(TIERRA)||defined(ARGTIE)||defined(PROBE) */


#ifdef TIERRA
#ifdef SIGBLOCK
EXTERN sigset_t SigSet;
#endif /* SIGBLOCK */
#endif /* TIERRA */

#if defined(TIERRA)||defined(ARGTIE)||\
    defined(GENALIGN)||defined(THREADTREE)||\
    defined(PROBE)||defined(SOUPUPDTRC)
EXTERN int32_t InstNum;      /* number of instructions in set */
EXTERN int8_t Buf85[85];    /* nice global text buff for all sorts of messages */
EXTERN int8_t Buf85a[85];   /* nice global text buff for all sorts of messages */
EXTERN int8_t Buf85b[85];   /* nice global text buff for all sorts of messages */
#endif /* defined(TIERRA)||defined(ARGTIE)||
          defined(GENALIGN)||defined(THREADTREE)||
          defined(PROBE)||
          defined(SOUPUPDTRC) */

#if defined(TIERRA)||defined(ARGTIE)||\
    defined(GENALIGN)||defined(THREADTREE)||\
    defined(PROBE)||\
    defined(SOUPUPDTRC)
extern int32_t XDRBufMaxSize; /* max XDR encode/decode buffer size */
EXTERN int8_t Fbuf[90]; /* global text buff for FEPrintf & FEError messages */
EXTERN int8_t Buff[120];    /* nice global text buff for all sorts of messages */
#endif /* defined(TIERRA)||defined(ARGTIE)||
          defined(GENALIGN)||defined(THREADTREE)||
          defined(PROBE)||
          defined(SOUPUPDTRC) */

#endif /* LEXTERN_H */
