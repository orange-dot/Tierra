/* @(#)soup_in.h 1.15 1/19/95 */
/* soup_in.h 30-3-98 default parameters for the Tierra Simulator */
/* Tierra Simulator V5.0: Copyright (c) 1991 - 1998 */
/* Tom Ray & Virtual Life */

/*
 * sccsid: @(#)soup_in.h 1.5 7/21/92
 */

#ifndef SOUP_IN_H
#define SOUP_IN_H

#include "license.h"

#ifdef TIERRA
int32_t BrkupSiz = 1024; /* size of output file in K: break.1, break.2 ... */
int32_t CumGeneBnk = 0;  /* Use cumulative gene files, or overwrite */
int32_t debug = 0;       /* 0 = off, 1 = on, printf statements for debugging */
int32_t DiskBank = 1;    /* turn disk-genebanker on and off */
int32_t DiskOut = 1;     /* output data to disk (1 = on, 0 = off) */
int32_t FindTimeM = 0;   /* set trap at certain InstExe, for debugging */
int32_t FindTimeI = 0;   /* set trap at certain InstExe, for debugging */
int32_t GeneBnkerOvrd = 0;
int32_t DeconstructOn = 0; /* instruction trace log switch */
int32_t MaxSigBufSiz = 8; /* max signal buffer size */
int32_t MaxFreeBlocks = 600; /* initial # of structure for memory allocation */
int32_t SaveFreq = 100;  /* frequency of saving core_out, soup_out and list */
int32_t SavRenewMem = 1; /* free and renew dynamic memory after saving to disk */
int32_t SavMinNum = 2;   /* minimum number of individuals to save genotype */
float SavThrMem = (float).015; /* threshold memory occupancy to save genotype */
float SavThrPop = (float).015; /* threshold population proportion to save genotype */
int32_t TierraLog = 0; /* 0 = no log file, 1 = write tierra.log file to disk */
int32_t ThreadAnalysis = 0; /* 0 = thread analysis off, 1 = thread analysis on */
int32_t SplitTissueAna = 0; /* 0 = do not collect split tissue data */
                         /* 1 = collect split tissue data */
int32_t SouUpdTrk = 0; /* 0 = do not track soup memory updates */
                    /* 1 = track soup memory updates */
int32_t ThrdAnaMaxFec = -1;
int32_t ThrdAnaStop = 0;
int32_t ThrdAnaTrmCode = 0;
int32_t ThrdAnaPartSave = 0;
int32_t DeadMemInit=0;   /* 0 = no change */
                      /* 1 = zero      */
                      /* 2 = randomize */
int32_t TierraSleep = 0; /* sleep (sec) if key or mouse detected 0 - no sleep */
                      /* for Win32 - if > 0 sleep on signal */
int32_t WatchExe = 0;      /* mark executed instructions in genome in genebank */
int32_t WatchMov = 0;      /* set mov bits in genome in genebank */
int32_t WatchTem = 0;      /* set template bits in genome in genebank */
int32_t TierraNice = 19;        /* Nice value for cpu */
uint16_t MonPort = 17501; /*  Port number for network monitor */
uint16_t MigrCtrlPort = 17503; /*  Port number for Beagle short connexion */
int32_t alive = 500;    /* how many millions of instruction will we run */
int32_t AliveGen=1;     /* 0=alive in InstExe.m, 1=alive in generations */
float DistFreq = (float).3; /* freq of disturbance, factor of recovery time */
float DistProp = (float).2; /* prop of population affected by disturbance */
int32_t DivSameSiz = 0; /* produce offspring of same size, stop size change */
int32_t DivSameGen = 0; /* produce offspring of same genotype, stop evolution */
int32_t DropDead = 5;   /* stop system if no reproduction in last x million */
int32_t MinSpeed = -1; /* min speed to continue run (-1 = no effect) */
int32_t EjectRate = 50; /* rate at which cells are randomly ejected from soup */
int32_t GenPerBkgMut = 16; /* mut rate control by generations ("cosmic ray") */
int32_t GenPerFlaw = 32;   /* flaw control by generations */
int32_t GenPerMovMut = 8; /* mutation rate control by generations (copy mut) */
int32_t GenPerDivMut = 64;
int32_t GenPerCroInsSamSiz = 64;
int32_t GenPerInsIns = 64;
int32_t GenPerDelIns = 64;
int32_t GenPerCroIns = 64;
int32_t GenPerDelSeg = 64;
int32_t GenPerInsSeg = 64;
int32_t GenPerCroSeg = 64;
float MutBitProp = (float).2; /* proportion of mutations that are bit flips */
int8_t IMapFile[80] = "opcode.map";  /* map of instructions set into space */
float JmpSouTra = (float)1.;     /* source track switches per average size */
float JumpTrackProb = (float).2; /* prob of switching track during jump of IP */
int32_t LazyTol = 5; /* tolerance for non-reproductive cells */
int32_t MalMode = 2;   /* 0 = first fit, 1 = better fit, 2 = random preference,
                       3 = near mother's address, 4 = near dx address,
                       5 = near top of stack address */
int32_t MalReapTol = 1;/* 0 = reap by queue, 1 = reap oldest creat wthn MalTol */
int32_t MalSamSiz = 0; /* force memory alloc to be same size as parent */
int32_t MalTol = 5;    /* multiple of avgsize to search for free block */
int32_t MateSizeEp = 1;   /* critters size +- val => allowed to mate with */
int32_t MaxCpuPerCell = 16;   /* maximum number of CPUs allowed per cell */
int32_t MaxIOBufSiz = 8;      /* maximum size for IOS buffer */
float MaxMalMult = (float)3.; /* multiple of cell size allowed for mal() */
int32_t MaxPutBufSiz = 4;     /* maximum size for put IO buffer */
int32_t MaxGetBufSiz = 4;     /* maximum size for get IO buffer */
int32_t MinCellSize = 12;     /* minimum size for cells */
int32_t MinGenMemSiz = 12;    /* minimum size for genetic memory of cells */
int32_t MinTemplSize = 1;     /* minimum size for templates */
float MovPropThrDiv = (float).7;  /* min prop of dghtr cell filled by mov */
int32_t MemModeFree = 0; /* unix chmod for when mem is dealloced,  */
int32_t MemModeMine = 0; /* unix chmod for when mem is owned by creature,  */
int32_t MemModeProt = 2; /* unix chmod, mem is owned by another creature */
int32_t new_soup = 1;    /* 1 = this a new soup, 0 = restarting an old run */
int32_t NumCellsMin = 1; /* minimum # cells allowed (after inoculation) */
double PhotonPow = 1.5; /* power for photon match slice size */
int32_t PhotonWidth = 8;   /* amount by which photons slide to find best fit */
int8_t PhotonWord[80] = "chlorophill";  /* word used to define photon */
float PutLimit = (float)20.;    /* distance for intercellular communication */
float ReapRndProp = (float)0.0; /* rnd prop of top of reaper Q to reap from */
float SearchLimit = (float)5.;  /* distance for template search */
int32_t AbsSearchLimit = 0;  /* absolute template search range limit */
int32_t seed = 0; /* seed for random number generator, 0 uses time to set seed */
int32_t SizDepSlice = 1; /* set slice size by size of creature */
double SlicePow = 1;  /* set power for slice size, use when SizDepSlice = 1 */
double CpuLoadLimitProp = 1.0; /* portion of CpuLoadLimitPeriod to run */
int32_t CpuLoadLimitPeriod = 0; /* seconds, default 0 - no cpu load limit */
int32_t SliceSize = 25;  /* slice size when SizDepSlice = 0 */
int32_t SliceStyle = 2;  /* choose style of determining slice size */
float SlicFixFrac = (float)0.; /* fixed fraction of slice size */
float SlicRanFrac = (float)2.; /* random fraction of slice size */
int32_t SpeedUpdate = 60; /* freq, in seconds, of updating calculation of speed */
int32_t StrictIP = 1; /* 1 = IP must be valid, 0 = IP mapped by Hamming dist */
int32_t MinSoupSize=60000L; /* min size of soup in instructions */
int32_t MaxSoupSize=60000L; /* max size of soup in instructions */
Event DistNext = {0,0};   /* time of next disturbance */
int32_t M_tvWait_sec = 25;    /* time out for select in OV mode (sec.) */
int32_t M_OV_threshold = 100; /* Threshold for time out in OV mode */

int8_t GenebankPath[80] = "gb/";   /* path for genebanker output */



InstDef idt[] =
{   {0, 1, "nop0", nop, pnop, "", {0}},  /* no decode args */
    {0, 1, "nop1", nop, pnop, "", {0}},  /* no decode args */
    {0, 1, "add", add, dec1d2s, "", {0}},  /* "rrr" */
    {0, 1, "add2", add, dec1d2s, "", {0}},  /* "rrr" */
    {0, 1, "adrb", adr, decadr, "", {0}},  /* "rr  " */
    {0, 1, "adrf", adr, decadr, "", {0}},  /* "rr  " */
    {0, 1, "adro", adr, decadr, "", {0}},  /* "rr  " */
    {0, 1, "and", and, dec1d2s, "", {0}},  /* "rrr" */
    {0, 1, "and2", and, dec1d2s, "", {0}},  /* "rrr" */
    {0, 1, "call", tcall, ptcall, "", {0}},  /* no decode args */
    {0, 1, "clrf", clrf, pnop, "", {0}},  /* no decode args */
    {0, 1, "clrfi", clrfi, pnop, "", {0}},  /* no decode args */
    {0, 1, "clrrf", clrrf, pnop, "", {0}},  /* no decode args */
    {0, 1, "csync", csync, pnop, "", {0}},  /* no decode args */
    {0, 1, "dec", add, dec1d1s, "", {0}},  /* "rr" */
    {0, 1, "dec2", add, dec1d1s, "", {0}},  /* "rr" */
    {0, 1, "dec4", add, dec1d1s, "", {0}},  /* "rr" */
    {0, 1, "decC", add, dec1d1s, "cc", {0}},  /* "cc" */
    {0, 1, "div", idiv, dec1d2s, "", {0}},  /* "r" */
    {0, 1, "div2", idiv, dec1d2s, "", {0}},  /* "r" */
    {0, 1, "divide", divide, dec2s, "", {0}},  /* "rr" */
    {0, 1, "enter", enter, pnop, "", {0}},  /* no decode args */
    {0, 1, "exch", exch, dec2s, "", {0}},  /* "rr" */
    {0, 1, "getregs", getregs, dec1s, "t", {0}},  /* "#" */
    {0, 1, "halt", halt, pnop, "", {0}},  /* no decode args */
    {0, 1, "ifE", skip, dec2s, "", {0}},  /* "rr" */
    {0, 1, "ifS", skip, dec2s, "", {0}},  /* "rr" */
    {0, 1, "ifZ", skip, dec2s, "", {0}},  /* "rr" */
    {0, 1, "ifequal", skip, dec2s, "", {0}},  /* "rr" */
    {0, 1, "ifgrtr", skip, dec2s, "", {0}},  /* "rr" */
    {0, 1, "ifless", skip, dec2s, "", {0}},  /* "rr" */
    {0, 1, "ifsig", skip, dec2s, "", {0}},  /* "rr" */
    {0, 1, "ifz", skip, dec2s, "", {0}},  /* "rr" */
    {0, 1, "inc", add, dec1d1s, "", {0}},  /* "rr" */
    {0, 1, "incA", add, dec1d1s, "aa", {0}},  /* "aa" */
    {0, 1, "incB", add, dec1d1s, "bb", {0}},  /* "bb" */
    {0, 1, "incC", add, dec1d1s, "cc", {0}},  /* "cc" */
    {0, 1, "jmpb", adr, decjmp, "", {0}},  /* "r" */
    {0, 1, "jmpf", adr, decjmp, "", {0}},  /* "r" */
    {0, 1, "jmpo", adr, decjmp, "", {0}},  /* "r" */
    {0, 1, "join", join, pnop, "", {0}},  /* no decode args */
    {0, 1, "mal", malchm, dec1d3s, "", {0}},  /* "rr r" */
    {0, 1, "movBA", movdd, dec1d1s, "ba", {0}},  /* "ba" */
    {0, 1, "movDC", movdd, dec1d1s, "dc", {0}},  /* "dc" */
    {0, 1, "movdd", movdd, dec1d1s, "", {0}},  /* "rr" */
    {0, 1, "movdi", movdi, pmovdi, "", {0}},  /* "rr" */
    {0, 1, "movdi2", movdi, pmovdi, "", {0}},  /* "rr" */
    {0, 1, "movdi4", movdi, pmovdi, "", {0}},  /* "rr" */
    {0, 1, "movid", movid, pmovid, "", {0}},  /* "rr" */
    {0, 1, "movid2", movid, pmovid, "", {0}},  /* "rr" */
    {0, 1, "movid4", movid, pmovid, "", {0}},  /* "rr" */
    {0, 1, "movii", movii, pmovii, "", {0}},  /* "rr" */
    {0, 1, "movii2", movii, pmovii, "", {0}},  /* "rr" */
    {0, 1, "movii4", movii, pmovii, "", {0}},  /* "rr" */
    {0, 1, "mul", mul, dec1d2s, "", {0}},  /* "r" */
    {0, 1, "mul2", mul, dec1d2s, "", {0}},  /* "r" */
    {0, 1, "not", not, dec1d, "", {0}},  /* "r" */
    {0, 1, "notl", notl, dec1d, "", {0}},  /* "rr" */
    {0, 1, "not0", not0, dec1d, "", {0}},  /* "rr" */
    {0, 1, "offAACD", offset, dec1d3s, "aacd", {0}},  /* "aacd" */
    {0, 1, "offBBCD", offset, dec1d3s, "bbcd", {0}},  /* "bbcd" */
    {0, 1, "offset", offset, dec1d3s, "", {0}},  /* "rrrr" */
    {0, 1, "ior", ior, dec1d2s, "", {0}},  /* "rrr" */
    {0, 1, "ior2", ior, dec1d2s, "", {0}},  /* "rrr" */
    {0, 1, "pop", pop, dec1d, "", {0}},  /* "r" */
    {0, 1, "popA", pop, dec1d, "a", {0}},  /* "a" */
    {0, 1, "popB", pop, dec1d, "b", {0}},  /* "b" */
    {0, 1, "popC", pop, dec1d, "c", {0}},  /* "c" */
    {0, 1, "popD", pop, dec1d, "d", {0}},  /* "d" */
    {0, 1, "popE", pop, dec1d, "e", {0}},  /* "e" */
    {0, 1, "popF", pop, dec1d, "f", {0}},  /* "f" */
    {0, 1, "push", push, dec1s, "", {0}},  /* "r" */
    {0, 1, "pushA", push, dec1s, "a", {0}},  /* "a" */
    {0, 1, "pushB", push, dec1s, "b", {0}},  /* "b" */
    {0, 1, "pushC", push, dec1s, "c", {0}},  /* "c" */
    {0, 1, "pushD", push, dec1s, "d", {0}},  /* "d" */
    {0, 1, "pushE", push, dec1s, "e", {0}},  /* "e" */
    {0, 1, "pushF", push, dec1s, "f", {0}},  /* "f" */
    {0, 1, "rand", movdd, dec1d1s, "", {0}},  /* "rr" */
    {0, 1, "ret", pop, dec1d, "", {0}},  /* no decode args */
    {0, 1, "rolld", rolld, pnop, "", {0}},  /* no decode args */
    {0, 1, "rollu", rollu, pnop, "", {0}},  /* no decode args */
    {0, 1, "shl", shl, dec1d, "", {0}},  /* "r" */
    {0, 1, "shr", shr, dec1d, "", {0}},  /* "r" */
    {0, 1, "slicexit", slicexit, pnop, "", {0}},  /* no decode args */
    {0, 1, "split", split, dec1d1s, "", {0}},  /* "rr" */
    /* Ray's network instructions on the multi-soup transport (Phase 7b,
     * multisoup.c); without --soup they only set the error flag */
    {0, 1, "surf", migrate, dec1s, "", {0}},  /* "r" */
    {0, 1, "surff", migrate, dec1s, "", {0}},  /* "r" */
    {0, 1, "tpings", tpingsnd, dec1s, "", {0}},  /* "r" */
    {0, 1, "tpingr", tpingrec, dec1d, "", {0}},  /* "r" */
    {0, 1, "getip", getip, dec1d, "", {0}},  /* "r" */
    {0, 1, "getipp", getipp, dec1d, "", {0}},  /* "r" */
    {0, 1, "getippf", getipp, dec1d, "", {0}},  /* "r" */
    {0, 1, "stup", stup, pnop, "", {0}},  /* no decode args */
    {0, 1, "stdn", stdn, pnop, "", {0}},  /* no decode args */
    {0, 1, "sub", add, dec1d2s, "", {0}},  /* "rrr" */
    {0, 1, "sub2", add, dec1d2s, "", {0}},  /* "rrr" */
    {0, 1, "subAAC", add, dec1d2s, "aac", {0}},  /* "bac" */
    {0, 1, "subBAC", add, dec1d2s, "bac", {0}},  /* "bac" */
    {0, 1, "subCAB", add, dec1d2s, "cab", {0}},  /* "cab" */
    {0, 1, "subCBA", add, dec1d2s, "cba", {0}},  /* "cba" */
    {0, 1, "subCCD", add, dec1d2s, "ccd", {0}},  /* "ccd" */
    {0, 1, "togbf", togbf, pnop, "", {0}},  /* no decode args */
    {0, 1, "togdf", togdf, pnop, "", {0}},  /* no decode args */
    {0, 1, "toger", toger, pnop, "", {0}},  /* no decode args */
    {0, 1, "togsr", togsr, pnop, "", {0}},  /* no decode args */
    {0, 1, "togdr", togdr, pnop, "", {0}},  /* no decode args */
    {0, 1, "ttime", ttime, dec1d, "", {0}},  /* no decode args */
    {0, 1, "xor", xor, dec1d2s, "", {0}},  /* "rrr" */
    {0, 1, "xor2", xor, dec1d2s, "", {0}},  /* "rrr" */
    {0, 1, "zero", movdd, dec1d1s, "", {0}},  /* "rr" */
    {0, 1, "zeroD", movdd, dec1d1s, "dd", {0}},  /* "dd" */
    /* experiment instructions, active only in maps that name them
     * (s1a.c, experiment.c) */
    {0, 1, "movix", movix, pmovii, "", {0}},  /* "rr" */
    {0, 1, "rndD", rndD, prndD, "", {0}},  /* "r" */
    {0, 1, "nnx", nnx, pnnx, "", {0}},  /* "rr", template (s1nn.c) */
    {0, 1, "nand", nand, dec1d2s, "", {0}},  /* "rrr" (world.c) */
    {0, 1, "inp", inp, prndD, "", {0}},  /* "r" */
    {0, 1, "out", out, prndD, "", {0}},  /* "r" */
    {0, 1, "nopX", nop, pnop, "", {0}},  /* no decode args */
    /* ecology E (ecology.c) */
    {0, 1, "divc", divc, dec2s, "", {0}},  /* "rr" */
    {0, 1, "lay", lay, pnop, "", {0}},  /* no decode args */
    {0, 1, "take", take, ptake, "", {0}},  /* "rr", template */
    {0, 1, "try", tryins, ptry, "", {0}},  /* template */
#ifdef IO
    {0, 1, "get", get, dec1d1s, "", {0}},  /* "r" */
    {0, 1, "put", put, dec1d1s, "", {0}},  /* "rr" */
    {0, 1, "puticc", puticc, pputicc, "", {0}},  /* "rr" */
#endif                          /* IO */
    {0, 1, "trso", NULL, NULL, "", {0}},
    {0, 1, "trde", NULL, NULL, "", {0}},
    {0, 1, "trex", NULL, NULL, "", {0}},
#ifdef SHADOW
    {0, 1, "A", regorder, dec1s, "a", {0}},  /* "a" */
    {0, 1, "B", regorder, dec1s, "b", {0}},  /* "b" */
    {0, 1, "C", regorder, dec1s, "c", {0}},  /* "c" */
    {0, 1, "D", regorder, dec1s, "d", {0}},  /* "d" */
#else                           /* SHADOW */
    {0, 1, "A", NULL, NULL, "", {0}},
    {0, 1, "B", NULL, NULL, "", {0}},
    {0, 1, "C", NULL, NULL, "", {0}},
    {0, 1, "D", NULL, NULL, "", {0}},
#endif                          /* SHADOW */
    {0, 1, "END", NULL, NULL, "", {0}}  /* this line must be last! */
};
#endif /* TIERRA */

#if defined(TIERRA)||defined(ARGTIE)
int32_t hangup = 0;   /* 0 = exit on error, 1 = hangup on error for debugging */
double MinComSizRat = 0.41; /* >= MinComSizRat : same narrow tissue */
double LifeCycFrct = -1.0;  /* taev_instP<= LifeCycFrct :     */
                            /* list gene as executed in       */
                            /* selected portion of life cycle */
#endif /* defined(TIERRA)||defined(ARGTIE) */

#if defined(TIERRA)||defined(PROBE)||defined(ARGTIE)
int32_t GeneBnker = 0;   /* turn genebanker on and off */
int32_t NumCells = 1;    /* # of creatures and gaps used to inoculate new soup */
#endif /* defined(TIERRA)||defined(PROBE)||defined(ARGTIE) */

#if defined(TIERRA)||defined(ARGTIE)||\
    defined(GENALIGN)||defined(THREADTREE)||\
    defined(PROBE)||defined(SOUPUPDTRC)
int32_t XDRBufMaxSize = 200000; /* max XDR encode/decode buffer size */
#endif /* defined(TIERRA)||defined(ARGTIE)||
          defined(GENALIGN)||defined(THREADTREE)||
          defined(PROBE)||defined(SOUPUPDTRC) */

#endif /* SOUP_IN_H */
