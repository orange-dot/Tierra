/* @(#)tsetup.c    1.4 11/25/94 */
/* tsetup.c 30-3-98 setup routines for the Tierra Simulator */
/* Tierra Simulator V5.0: Copyright (c) 1991 - 1998 */
/* Tom Ray & Virtual Life */
/* MemProf labels: #19XX, in use: 1900-1907 */
/* FEError labels: #19XX, in use: 1908-1910, 1912-1917, 1920-1923, 1925-1931 */


#include "license.h"
#include "tierra.h"
#include "globals.h"
#ifdef TIEAUDIO
#include "tieaudsrv.h"
#endif /* TIEAUDIO */



int8_t corefile[120];

/*
 * GetAVar - read or set Tierra parameter values
 *
 * data - pointer to parameter name
 * alterflag = 0 - examine parameter
 *             1 - alter parameter where permitted while running
 *             2 - run restart
 *
 * Returns:
 */
int8_t GetAVar(int8_t *data, int32_t alterflag, int32_t MonReq, int32_t buflen)
{   int32_t rtncode, fldwdth;
    char fmtbuf[MAXPRINTFMTSIZ], *fldnam;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    rtncode=0;
    vqu.type = '0';
    switch (*data)
    {   case 'a':
        if (!strncmp((const char *)data, (const char *)"alive", 5))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])), (const char *)"alive", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", alive);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"alive = %d", &alive);
            vqu.type = 'i';
            vqu.i = alive;
            rtncode=1;
            break;
        }
        break;
    case 'A':
        if ((rtncode = EcoVar(data, alterflag, MonReq)))  /* ArtDiscount */
            break;
        if(!strncmp((const char *)data,
           (const char *)"AbsSearchLimit", 14))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"AbsSearchLimit", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", AbsSearchLimit);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"AbsSearchLimit = %d", &AbsSearchLimit);
            vqu.type = 'i';
            vqu.i = AbsSearchLimit;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"AliveGen", 8))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])), (const char *)"AliveGen", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", AliveGen);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"AliveGen = %d", &AliveGen);
            vqu.type = 'i';
            vqu.i = AliveGen;
            rtncode=1;
            break;
        }

#ifdef TIEAUDIO
        if (!strncmp((const char *)data,
            (const char *)"AudConnProcFreq", 15))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"AudConnProcFreq", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", AudConnProcFreq);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"AudConnProcFreq = %d", &AudConnProcFreq);
            vqu.type = 'i';
            vqu.i = AudConnProcFreq;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"AudioPopThresh", 14))
        {   if (MonReq)                                       
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"AudioPopThresh", TARRAYSIZE(vqu.name));                 
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", AudioPopThresh);
            }                                                 
            else if (alterflag)                               
            {   sscanf((const char *)data,
                    (const char *)"AudioPopThresh = %d", &AudioPopThresh);
            }                                                 
            vqu.type = 'i';                                   
            vqu.i = AudioPopThresh;                                 
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"AudioPort", 9))
        {   if (MonReq)                                       
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"AudioPort", TARRAYSIZE(vqu.name));                 
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", AudioPort);
            }                                                 
            else if (alterflag)                               
            {   sscanf((const char *)data,
                    (const char *)"AudioPort = %d", &AudioPort);
            }                                                 
            vqu.type = 'i';                                   
            vqu.i = AudioPort;                                 
            rtncode=1;
            break;
        }
#endif /* TIEAUDIO */

        break;
    case 'd':
        if (!strncmp((const char *)data,
            (const char *)"debug", 5))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"debug", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", debug);
            }
            else if (alterflag)
            {   if (alterflag == 2)
                    sscanf((const char *)data,
                        (const char *)"debug = %d", &debug);
                else
                {   rtncode=0;
                    break;
                }
            }
            vqu.type = 'i';
            vqu.i = debug;
            rtncode=1;
            break;
        }
        break;
    case 'h':
        if (!strncmp((const char *)data, (const char *)"hangup", 6))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"hangup", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", hangup);
            }
            else if (alterflag)
            {   if (alterflag == 2)
                    sscanf((const char *)data,
                        (const char *)"hangup = %d", &hangup);
                else
                {   rtncode=0;
                    break;
                }
            }
            vqu.type = 'i';
            vqu.i = hangup;
            rtncode=1;
            break;
        }
        break;
    case 'n':
        if (!strncmp((const char *)data, (const char *)"new_soup", 8))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"new_soup", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", new_soup);
            }
            else if (alterflag)
            {   if (alterflag == 2)
                    sscanf((const char *)data,
                        (const char *)"new_soup = %d", &new_soup);
                else
                {   rtncode=0;
                    break;
                }
            }
            vqu.type = 'i';
            vqu.i = new_soup;
            rtncode=1;
            break;
        }
        break;
    case 's':
        if (!strncmp((const char *)data, (const char *)"seed", 4))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"seed", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", seed);
            }
            else if (alterflag)
            {   if (alterflag == 2)
                    sscanf((const char *)data,
                        (const char *)"seed = %d", &seed);
                else
                {   rtncode=0;
                    break;
                }
            }
            vqu.type = 'i';
            vqu.i = seed;
            rtncode=1;
            break;
        }
        break;
    case 'B':
        if (!strncmp((const char *)data, (const char *)"BrkupSiz", 8))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"BrkupSiz", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", BrkupSiz);
            }
            else if (alterflag)
            {   if (alterflag == 2)
                    sscanf((const char *)data,
                        (const char *)"BrkupSiz = %d", &BrkupSiz);
                else
                {   rtncode=0;
                    break;
                }
            }
            vqu.type = 'i';
            vqu.i = BrkupSiz;
            rtncode=1;
            break;
        }
        break;
    case 'C':
        if ((rtncode = EcoVar(data, alterflag, MonReq)))  /* ecology.c */
            break;
        if (!strncmp((const char *)data,
            (const char *)"CpuLoadLimitPeriod", 18))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"CpuLoadLimitPeriod", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value),
                    "%d", CpuLoadLimitPeriod);
            }
            else if (alterflag)
            {   if (alterflag == 2)
                    sscanf((const char *)data,
                        (const char *)"CpuLoadLimitPeriod = %d",
                        &CpuLoadLimitPeriod);
                else
                {   rtncode=0;
                    break;
                }
            }
            vqu.type = 'i';
            vqu.i = CpuLoadLimitPeriod;
            rtncode=1;
            break;
        }
        if (!strncmp((char *)data, (char *)"CpuLoadLimitProp", 16))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"CpuLoadLimitProp", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value),
                    "%f", CpuLoadLimitProp);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"CpuLoadLimitProp = %lf",
                    &CpuLoadLimitProp);
            vqu.type = 'd';
            vqu.d = CpuLoadLimitProp;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data,
            (const char *)"CumGeneBnk", 10))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"CumGeneBnk", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", CumGeneBnk);
            }
            else if (alterflag)
            {   if (alterflag == 2)
                    sscanf((const char *)data,
                        (const char *)"CumGeneBnk = %d", &CumGeneBnk);
                else
                {   rtncode=0;
                    break;
                }
            }
            vqu.type = 'i';
            vqu.i = CumGeneBnk;
            rtncode=1;
            break;
        }
        break;

    case 'D':
        if (!strncmp((const char *)data,
            (const char *)"DeconstructOn", 13))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"DeconstructOn", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", DeconstructOn);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"DeconstructOn = %d",
                    &DeconstructOn);
            vqu.type = 'i';
            vqu.i = DeconstructOn;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"DiskBank", 8))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"DiskBank", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", DiskBank);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"DiskBank = %d", &DiskBank);
            vqu.type = 'i';
            vqu.i = DiskBank;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"DiskOut", 7))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"DiskOut", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", DiskOut);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"DiskOut = %d", &DiskOut);
            vqu.type = 'i';
            vqu.i = DiskOut;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"DistFreq", 8))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"DistFreq", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%f", DistFreq);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"DistFreq = %f", &DistFreq);
            vqu.type = 'f';
            vqu.f = DistFreq;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"DistProp", 8))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"DistProp", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%f", DistProp);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"DistProp = %f", &DistProp);
            vqu.type = 'f';
            vqu.f = DistProp;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"DivSameSiz", 10))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"DivSameSiz", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", DivSameSiz);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"DivSameSiz = %d", &DivSameSiz);
            vqu.type = 'i';
            vqu.i = DivSameSiz;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"DivSameGen", 10))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"DivSameGen", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", DivSameGen);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"DivSameGen = %d", &DivSameGen);
            vqu.type = 'i';
            vqu.i = DivSameGen;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"DropDead", 8))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"DropDead", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", DropDead);
            }
            else if (alterflag)
            {   if (alterflag == 2)
                    sscanf((const char *)data,
                        (const char *)"DropDead = %d", &DropDead);
                else
                {   rtncode=0;
                    break;
                }
            }
            vqu.type = 'i';
            vqu.i = DropDead;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"DistNext.m", 10))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"DistNext.m", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", DistNext.m);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"DistNext.m = %d", &(DistNext.m));
            vqu.type = 'i';
            vqu.i = DistNext.m;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"DistNext.i", 10))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"DistNext.i", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", DistNext.i);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"DistNext.i = %d", &(DistNext.i));
            vqu.type = 'i';
            vqu.i = DistNext.i;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"DeadMemInit", 11))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"DeadMemInit", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", DeadMemInit);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"DeadMemInit = %d",
                    &DeadMemInit);
            vqu.type = 'i';
            vqu.i = DeadMemInit;
            rtncode=1;
            break;
        }
        break;
    case 'E':
        if (!strncmp((const char *)data, (const char *)"EjectRate", 9))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"EjectRate", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", EjectRate);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"EjectRate = %d", &EjectRate);
            vqu.type = 'i';
            vqu.i = EjectRate;
            rtncode=1;
            break;
        }
        break;
    case 'F':
        if (!strncmp((const char *)data, (const char *)"FindTimeM", 9))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"FindTimeM", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", FindTimeM);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"FindTimeM = %d", &FindTimeM);
            vqu.type = 'i';
            vqu.i = FindTimeM;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"FindTimeI", 9))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"FindTimeI", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", FindTimeI);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"FindTimeI = %d", &FindTimeI);
            vqu.type = 'i';
            vqu.i = FindTimeI;
            rtncode=1;
            break;
        }
        break;
    case 'G':
        if (!strncmp((const char *)data, (const char *)"GeneBnker", 9))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"GeneBnker", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", GeneBnker);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"GeneBnker = %d", &GeneBnker);
            vqu.type = 'i';
            vqu.i = GeneBnker;
            rtncode=1;
            break;
        }
        fldnam="GenebankPath";
        if (!strncmp((const char *)data, (const char *)fldnam, strlen(fldnam)))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)fldnam, TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%s", GenebankPath);
            }
            else if (alterflag)
            {   if (alterflag == 2)
                {   fldwdth=(sizeof(GenebankPath)<buflen)?
                        (int32_t)sizeof(GenebankPath):buflen;
                    /* %Ns stores up to N characters and a NUL (Phase 3) */
                    fldwdth--;
                    tsnprintf(&(fmtbuf[0]), TARRAYSIZE(fmtbuf),"%s = %s%d%s",
                        fldnam, "%", fldwdth, "s");
                    sscanf((const char *)data,
                        (const char *)(&(fmtbuf[0])), GenebankPath);
                }
                else
                {   rtncode=0;
                    break;
                }
            }
            vqu.type = 's';
            vqu.s = GenebankPath;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"GenPerBkgMut", 12))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"GenPerBkgMut", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", GenPerBkgMut);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"GenPerBkgMut = %d", &GenPerBkgMut);
            vqu.type = 'i';
            vqu.i = GenPerBkgMut;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"GenPerFlaw", 10))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"GenPerFlaw", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", GenPerFlaw);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"GenPerFlaw = %d", &GenPerFlaw);
            vqu.type = 'i';
            vqu.i = GenPerFlaw;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"GenPerMovMut", 12))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"GenPerMovMut", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", GenPerMovMut);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"GenPerMovMut = %d", &GenPerMovMut);
            vqu.type = 'i';
            vqu.i = GenPerMovMut;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"GenPerDivMut", 12))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"GenPerDivMut", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", GenPerDivMut);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"GenPerDivMut = %d", &GenPerDivMut);
            vqu.type = 'i';
            vqu.i = GenPerDivMut;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data,
            (const char *)"GenPerCroInsSamSiz", 18))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"GenPerCroInsSamSiz", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", GenPerCroInsSamSiz);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"GenPerCroInsSamSiz = %d",
                    &GenPerCroInsSamSiz);
            vqu.type = 'i';
            vqu.i = GenPerCroInsSamSiz;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"GenPerInsIns", 12))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"GenPerInsIns", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", GenPerInsIns);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"GenPerInsIns = %d", &GenPerInsIns);
            vqu.type = 'i';
            vqu.i = GenPerInsIns;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"GenPerDelIns", 12))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"GenPerDelIns", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", GenPerDelIns);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"GenPerDelIns = %d", &GenPerDelIns);
            vqu.type = 'i';
            vqu.i = GenPerDelIns;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"GenPerCroIns", 12))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"GenPerCroIns", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", GenPerCroIns);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"GenPerCroIns = %d", &GenPerCroIns);
            vqu.type = 'i';
            vqu.i = GenPerCroIns;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"GenPerDelSeg", 12))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"GenPerDelSeg", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", GenPerDelSeg);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"GenPerDelSeg = %d", &GenPerDelSeg);
            vqu.type = 'i';
            vqu.i = GenPerDelSeg;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"GenPerInsSeg", 12))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"GenPerInsSeg", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", GenPerInsSeg);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"GenPerInsSeg = %d", &GenPerInsSeg);
            vqu.type = 'i';
            vqu.i = GenPerInsSeg;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"GenPerCroSeg", 12))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"GenPerCroSeg", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", GenPerCroSeg);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"GenPerCroSeg = %d", &GenPerCroSeg);
            vqu.type = 'i';
            vqu.i = GenPerCroSeg;
            rtncode=1;
            break;
        }
        break;
    case 'H':
        break;
    case 'L':
        if (!strncmp((const char *)data, (const char *)"LazyTol", 7))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"LazyTol", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", LazyTol);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"LazyTol = %d", &LazyTol);
            vqu.type = 'i';
            vqu.i = LazyTol;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"LifeCycFrct", 11))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"LifeCycFrct", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%f", LifeCycFrct);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"LifeCycFrct = %lf", &LifeCycFrct);
            vqu.type = 'd';
            vqu.d = LifeCycFrct;
            rtncode=1;
            break;
        }
        break;
    case 'I':
        fldnam="IMapFile";
        if (!strncmp((const char *)data,
            (const char *)fldnam, strlen(fldnam)))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)fldnam, TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%s", IMapFile);
            }
            else if (alterflag)
            {   if (alterflag == 2)
                {   fldwdth=(sizeof(IMapFile)<buflen)?
                        (int32_t)sizeof(IMapFile):buflen;
                    /* %Ns stores up to N characters and a NUL (Phase 3) */
                    fldwdth--;
                    tsnprintf(&(fmtbuf[0]), TARRAYSIZE(fmtbuf),"%s = %s%d%s",
                        fldnam, "%", fldwdth, "s");
                    sscanf((const char *)data,
                        (const char *)(&(fmtbuf[0])), IMapFile);
                }
                else
                {   rtncode=0;
                    break;
                }
            }
            vqu.type = 's';
            vqu.s = IMapFile;
            rtncode=1;
            break;
        }
        break;
    case 'J':
        if (!strncmp((const char *)data, (const char *)"JmpSouTra", 9))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"JmpSouTra", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%f", JmpSouTra);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"JmpSouTra = %f", &JmpSouTra);
            vqu.type = 'f';
            vqu.f = JmpSouTra;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"JumpTrackProb", 13))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"JumpTrackProb", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%f", JumpTrackProb);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"JumpTrackProb = %f", &JumpTrackProb);
            vqu.type = 'f';
            vqu.f = JumpTrackProb;
            rtncode=1;
            break;
        }
        break;
    case 'M':
        if ((rtncode = EcoVar(data, alterflag, MonReq)))  /* MaxCellSize */
            break;
        if (!strncmp((const char *)data, (const char *)"MalMode", 7))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"MalMode", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", MalMode);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"MalMode = %d", &MalMode);
            vqu.type = 'i';
            vqu.i = MalMode;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"MalReapTol", 10))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"MalReapTol", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", MalReapTol);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"MalReapTol = %d", &MalReapTol);
            vqu.type = 'i';
            vqu.i = MalReapTol;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"MalSamSiz", 9))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"MalSamSiz", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", MalSamSiz);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"MalSamSiz = %d", &MalSamSiz);
            vqu.type = 'i';
            vqu.i = MalSamSiz;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"MalTol", 6))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"MalTol", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", MalTol);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"MalTol = %d", &MalTol);
            vqu.type = 'i';
            vqu.i = MalTol;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"MateSizeEp", 10))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"MateSizeEp", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", MateSizeEp);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"MateSizeEp = %d", &MateSizeEp);
            vqu.type = 'i';
            vqu.i = MateSizeEp;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"MaxCpuPerCell", 13))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"MaxCpuPerCell", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", MaxCpuPerCell);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"MaxCpuPerCell = %d", &MaxCpuPerCell);
            vqu.type = 'i';
            vqu.i = MaxCpuPerCell;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"MaxIOBufSiz", 11))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"MaxIOBufSiz", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", MaxIOBufSiz);
            }
            else if (alterflag)
            {   if (alterflag == 2)
                {   sscanf((const char *)data,
                        (const char *)"MaxIOBufSiz = %d", &MaxIOBufSiz);
                    if (MaxIOBufSiz < 2)
                        MaxIOBufSiz = 2;
                }
                else
                {   rtncode=0;
                    break;
                }
            }
            vqu.type = 'i';
            vqu.i = MaxIOBufSiz;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"MaxGetBufSiz", 12))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"MaxGetBufSiz", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", MaxGetBufSiz);
            }
            else if (alterflag)
            {   if (alterflag == 2)
                    sscanf((const char *)data,
                        (const char *)"MaxGetBufSiz = %d", &MaxGetBufSiz);
                else
                {   rtncode=0;
                    break;
                }
            }
            vqu.type = 'i';
            vqu.i = MaxGetBufSiz;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"MaxPutBufSiz", 12))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"MaxPutBufSiz", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", MaxPutBufSiz);
            }
            else if (alterflag)
            {   if (alterflag == 2)
                    sscanf((const char *)data,
                        (const char *)"MaxPutBufSiz = %d", &MaxPutBufSiz);
                else
                {   rtncode=0;
                    break;
                }
            }
            vqu.type = 'i';
            vqu.i = MaxPutBufSiz;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"MaxSigBufSiz", 12))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"MaxSigBufSiz", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", MaxSigBufSiz);
            }
            else if (alterflag)
            {   if (alterflag == 2)
                    sscanf((const char *)data,
                        (const char *)"MaxSigBufSiz = %d", &MaxSigBufSiz);
                else
                {   rtncode=0;
                    break;
                }
            }
            vqu.type = 'i';
            vqu.i = MaxSigBufSiz;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"MaxFreeBlocks", 13))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"MaxFreeBlocks", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", MaxFreeBlocks);
            }
            else if (alterflag)
            {   if (alterflag == 2)
                    sscanf((const char *)data,
                        (const char *)"MaxFreeBlocks = %d", &MaxFreeBlocks);
                else
                {   rtncode=0;
                    break;
                }
            }
            vqu.type = 'i';
            vqu.i = MaxFreeBlocks;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"MemModeFree", 11))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"MemModeFree", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", MemModeFree);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"MemModeFree = %d", &MemModeFree);
            vqu.type = 'i';
            vqu.i = MemModeFree;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"MemModeMine", 11))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"MemModeMine", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", MemModeMine);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"MemModeMine = %d", &MemModeMine);
            vqu.type = 'i';
            vqu.i = MemModeMine;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"MemModeProt", 11))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"MemModeProt", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", MemModeProt);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"MemModeProt = %d", &MemModeProt);
            vqu.type = 'i';
            vqu.i = MemModeProt;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"MaxMalMult", 10))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"MaxMalMult", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%f", MaxMalMult);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"MaxMalMult = %f", &MaxMalMult);
            vqu.type = 'f';
            vqu.f = MaxMalMult;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"MinCellSize", 11))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"MinCellSize", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", MinCellSize);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"MinCellSize = %d", &MinCellSize);
            vqu.type = 'i';
            vqu.i = MinCellSize;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"MinComSizRat", 12))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"MinComSizRat", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%f", MinComSizRat);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"MinComSizRat = %lf", &MinComSizRat);
            vqu.type = 'd';
            vqu.d = MinComSizRat;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"MinGenMemSiz", 12))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"MinGenMemSiz", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", MinGenMemSiz);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"MinGenMemSiz = %d", &MinGenMemSiz);
            vqu.type = 'i';
            vqu.i = MinGenMemSiz;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"MinSpeed", 8))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"MinSpeed", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", MinSpeed);
            }
            else if (alterflag)
            {   if (alterflag == 2)
                    sscanf((const char *)data,
                        (const char *)"MinSpeed = %d", &MinSpeed);
                else
                {   rtncode=0;
                    break;
                }
            }
            vqu.type = 'i';
            vqu.i = MinSpeed;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"MinTemplSize ", 12))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"MinTemplSize", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", MinTemplSize);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"MinTemplSize = %d", &MinTemplSize);
            vqu.type = 'i';
            vqu.i = MinTemplSize;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"MovPropThrDiv", 13))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"MovPropThrDiv", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%f", MovPropThrDiv);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"MovPropThrDiv = %f", &MovPropThrDiv);
            vqu.type = 'f';
            vqu.f = MovPropThrDiv;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"MutBitProp", 10))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"MutBitProp", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%f", MutBitProp);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"MutBitProp = %f", &MutBitProp);
            vqu.type = 'f';
            vqu.f = MutBitProp;
            rtncode=1;
            break;
        }

        if (!strncmp((const char *)data, (const char *)"MinSoupSize", 11))
        {   if (MonReq)                                       
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"MinSoupSize", TARRAYSIZE(vqu.name));                 
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", MinSoupSize);          
            }                                                 
            else if (alterflag)                               
            {   if (alterflag == 2)                           
                    sscanf((const char *)data,
                        (const char *)"MinSoupSize = %d", &MinSoupSize);
                else                                          
                {   rtncode=0;
                    break;
                }
            }                                                 
            vqu.type = 'i';                                   
            vqu.i = MinSoupSize;                                 
            rtncode=1;
            break;
        }

        if (!strncmp((const char *)data, (const char *)"MaxSoupSize", 11))
        {   if (MonReq)                                       
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"MaxSoupSize", TARRAYSIZE(vqu.name));                 
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", MaxSoupSize);
            }                                                 
            else if (alterflag)                               
            {   if (alterflag == 2)                           
                    sscanf((const char *)data,
                        (const char *)"MaxSoupSize = %d", &MaxSoupSize);
                else                                          
                {   rtncode=0;
                    break;
                }
            }                                                 
            vqu.type = 'i';                                   
            vqu.i = MaxSoupSize;                                 
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"MonPort", 7))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"MonPort", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%hu", MonPort);
            }
            else if (alterflag)
            {   if (alterflag == 2)
                    sscanf((const char *)data,
                        (const char *)"MonPort = %hu", &MonPort);
                else
                {   rtncode=0;
                    break;
                }
            }
            vqu.type = 'h';
            vqu.h = MonPort;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"MigrCtrlPort", 12))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"MigrCtrlPort", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%hu", MigrCtrlPort);
            }
            else if (alterflag)
            {   if (alterflag == 2)
                    sscanf((const char *)data,
                        (const char *)"MigrCtrlPort = %hu", &MigrCtrlPort);
                else
                {   rtncode=0;
                    break;
                }
            }
            vqu.type = 'h';
            vqu.h = MigrCtrlPort;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"M_tvWait_sec", 12))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"M_tvWait_sec", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", M_tvWait_sec);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"M_tvWait_sec = %d", &M_tvWait_sec);
            vqu.type = 'i';
            vqu.i = M_tvWait_sec;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"M_OV_threshold", 14))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"M_OV_threshold", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", M_OV_threshold);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"M_OV_threshold = %d", &M_OV_threshold);
            vqu.type = 'i';
            vqu.i = M_OV_threshold;
            rtncode=1;
            break;
        }
        break;
    case 'm':
        break;
    case 'N':
        if ((rtncode = NnxVar(data, alterflag, MonReq)))  /* s1nn.c */
            break;
        if (!strncmp((const char *)data, (const char *)"NumCellsMin", 11))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"NumCellsMin", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", NumCellsMin);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"NumCellsMin = %d", &NumCellsMin);
            vqu.type = 'i';
            vqu.i = NumCellsMin;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"NumCells", 8))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"NumCells", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", NumCells);
            }
            else if (alterflag)
            {   if (alterflag == 2)
                    sscanf((const char *)data,
                        (const char *)"NumCells = %d", &NumCells);
                else
                {   rtncode=0;
                    break;
                }
            }
            vqu.type = 'i';
            vqu.i = NumCells;
            rtncode=1;
            break;
        }
        break;
    case 'O':
        break;
    case 'P':
        if (!strncmp((const char *)data, (const char *)"PhotonPow", 9))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"PhotonPow", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%f", PhotonPow);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"PhotonPow = %lf", &PhotonPow);
            vqu.type = 'd';
            vqu.d = PhotonPow;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"PhotonWidth", 11))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"PhotonWidth", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", PhotonWidth);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"PhotonWidth = %d", &PhotonWidth);
            vqu.type = 'i';
            vqu.i = PhotonWidth;
            rtncode=1;
            break;
        }
        fldnam="PhotonWord";
        if (!strncmp((const char *)data, (const char *)fldnam, strlen(fldnam)))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)fldnam, TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%s", PhotonWord);
            }
            else if (alterflag)
            {   fldwdth=(sizeof(PhotonWord)<buflen)?
                    (int32_t)sizeof(PhotonWord):buflen;
                /* %Ns stores up to N characters and a NUL (Phase 3) */
                fldwdth--;
                tsnprintf(&(fmtbuf[0]), TARRAYSIZE(fmtbuf),"%s = %s%d%s",
                    fldnam, "%", fldwdth, "s");
                sscanf((const char *)data,
                    (const char *)(&(fmtbuf[0])), PhotonWord);
            }
            vqu.type = 's';
            vqu.s = PhotonWord;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"PutLimit", 8))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"PutLimit", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%f", PutLimit);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"PutLimit = %f", &PutLimit);
            vqu.type = 'f';
            vqu.f = PutLimit;
            rtncode=1;
            break;
        }
        break;
    case 'R':
        if ((rtncode = EcoVar(data, alterflag, MonReq)))  /* RamSize (A7) */
            break;
        if (!strncmp((const char *)data, (const char *)"ReapRndProp", 11))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"ReapRndProp", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%f", ReapRndProp);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"ReapRndProp = %f", &ReapRndProp);
            vqu.type = 'f';
            vqu.f = ReapRndProp;
            rtncode=1;
            break;
        }
        break;
    case 'S':
        if (!strncmp((const char *)data, (const char *)"SaveFreq", 8))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"SaveFreq", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", SaveFreq);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"SaveFreq = %d", &SaveFreq);
            vqu.type = 'i';
            vqu.i = SaveFreq;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"SavRenewMem", 11))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"SavRenewMem", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", SavRenewMem);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"SavRenewMem = %d", &SavRenewMem);
            vqu.type = 'i';
            vqu.i = SavRenewMem;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"SavMinNum", 9))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"SavMinNum", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", SavMinNum);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"SavMinNum = %d", &SavMinNum);
            vqu.type = 'i';
            vqu.i = SavMinNum;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"SavThrMem", 9))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"SavThrMem", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%f", SavThrMem);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"SavThrMem = %f", &SavThrMem);
            vqu.type = 'f';
            vqu.f = SavThrMem;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"SavThrPop", 9))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"SavThrPop", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%f", SavThrPop);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"SavThrPop = %f", &SavThrPop);
            vqu.type = 'f';
            vqu.f = SavThrPop;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"SearchLimit", 11))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"SearchLimit", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%f", SearchLimit);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"SearchLimit = %f", &SearchLimit);
            vqu.type = 'f';
            vqu.f = SearchLimit;
            rtncode=1;
            break;
        }
        if (!strncmp((const char *)data, (const char *)"SizDepSlice", 11))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"SizDepSlice", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", SizDepSlice);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"SizDepSlice = %d", &SizDepSlice);
            vqu.type = 'i';
            vqu.i = SizDepSlice;
            rtncode=1;
            break;
        }
        if (!strncmp((char *)data, (char *)"SlicePow", 8))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"SlicePow", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%f", SlicePow);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"SlicePow = %lf", &SlicePow);
            vqu.type = 'd';
            vqu.d = SlicePow;
            rtncode=1;
            break;
        }
        if (!strncmp((char *)data, (char *)"SliceSize", 9))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"SliceSize", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", SliceSize);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"SliceSize = %d", &SliceSize);
            vqu.type = 'i';
            vqu.i = SliceSize;
            rtncode=1;
            break;
        }
        if (!strncmp((char *)data, (char *)"SliceStyle", 10))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"SliceStyle", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", SliceStyle);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"SliceStyle = %d", &SliceStyle);
            vqu.type = 'i';
            vqu.i = SliceStyle;
            rtncode=1;
            break;
        }
        if (!strncmp((char *)data, (char *)"SlicFixFrac", 11))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"SlicFixFrac", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%f", SlicFixFrac);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"SlicFixFrac = %f", &SlicFixFrac);
            vqu.type = 'f';
            vqu.f = SlicFixFrac;
            rtncode=1;
            break;
        }
        if (!strncmp((char *)data, (char *)"SlicRanFrac", 11))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"SlicRanFrac", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%f", SlicRanFrac);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"SlicRanFrac = %f", &SlicRanFrac);
            vqu.type = 'f';
            vqu.f = SlicRanFrac;
            rtncode=1;
            break;
        }
        if (!strncmp((char *)data, (char *)"SoupSize", 8))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"SoupSize", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", SoupSize);
            }
            else if (alterflag)
            {   if (alterflag == 2)
                    sscanf((const char *)data,
                        (const char *)"SoupSize = %d", &SoupSize);
                else
                {   rtncode=0;
                    break;
                }
            }
            vqu.type = 'i';
            vqu.i = SoupSize;
            rtncode=1;
            break;
        }
        if (!strncmp((char *)data, (char *)"SpeedUpdate", 11))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"SpeedUpdate", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", SpeedUpdate);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"SpeedUpdate = %d", &SpeedUpdate);
            vqu.type = 'i';
            vqu.i = SpeedUpdate;
            rtncode=1;
            break;
        }
        if (!strncmp((char *)data, (char *)"SplitTissueAna", 14))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"SplitTissueAna", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", SplitTissueAna);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"SplitTissueAna = %d", &SplitTissueAna);
            vqu.type = 'i';
            vqu.i = SplitTissueAna;
            rtncode=1;
            break;
        }
        if (!strncmp((char *)data, (char *)"SouUpdTrk", 9))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"SouUpdTrk", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", SouUpdTrk);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"SouUpdTrk = %d", &SouUpdTrk);
            vqu.type = 'i';
            vqu.i = SouUpdTrk;
            rtncode=1;
            break;
        }
        if (!strncmp((char *)data, (char *)"StrictIP", 8))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"StrictIP", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", StrictIP);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"StrictIP = %d", &StrictIP);
            vqu.type = 'i';
            vqu.i = StrictIP;
            rtncode=1;
            break;
        }
        break;
    case 'T':
        if ((rtncode = EcoVar(data, alterflag, MonReq)))  /* ecology.c */
            break;
        if (!strncmp((char *)data, (char *)"ThreadAnalysis", 14))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"ThreadAnalysis", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", ThreadAnalysis);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"ThreadAnalysis = %d",
                    &ThreadAnalysis);
            vqu.type = 'i';
            vqu.i = ThreadAnalysis;
            rtncode=1;
            break;
        }

        if (!strncmp((char *)data, (char *)"ThrdAnaMaxFec", 13))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"ThrdAnaMaxFec", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", ThrdAnaMaxFec);
            }
            else if (alterflag)
                if(sscanf((const char *)data,
                   (const char *)"ThrdAnaMaxFec = %d",
                   &ThrdAnaMaxFec))
                   if((alterflag!=2)&&ThreadAnalysis)
                       ThrdAnaDatDump();
            vqu.type = 'i';
            vqu.i = ThrdAnaMaxFec;
            rtncode=1;
            break;
        }

        if (!strncmp((char *)data, (char *)"ThrdAnaPartSave", 15))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"ThrdAnaPartSave", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", ThrdAnaPartSave);
            }
            else if (alterflag)
                if(sscanf((const char *)data,
                    (const char *)"ThrdAnaPartSave = %d",
                    &ThrdAnaPartSave))
                   if((alterflag!=2)&&ThreadAnalysis)
                       ThrdAnaDatDump();
            vqu.type = 'i';
            vqu.i = ThrdAnaPartSave;
            rtncode=1;
            break;
        }

        if (!strncmp((char *)data, (char *)"ThrdAnaStop", 11))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"ThrdAnaStop", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", ThrdAnaStop);
            }
            else if (alterflag)
                if(sscanf((const char *)data,
                   (const char *)"ThrdAnaStop = %d",
                   &ThrdAnaStop))
                   if((alterflag!=2)&&ThreadAnalysis)
                       ThrdAnaDatDump();
            vqu.type = 'i';
            vqu.i = ThrdAnaStop;
            rtncode=1;
            break;
        }

        if (!strncmp((char *)data, (char *)"ThrdAnaTrmCode", 14))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"ThrdAnaTrmCode", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", ThrdAnaTrmCode);
            }
            else if (alterflag)
                if(sscanf((const char *)data,
                   (const char *)"ThrdAnaTrmCode = %d",
                   &ThrdAnaTrmCode))
                   if((alterflag!=2)&&ThreadAnalysis)
                       ThrdAnaDatDump();
            vqu.type = 'i';
            vqu.i = ThrdAnaTrmCode;
            rtncode=1;
            break;
        }

        if (!strncmp((char *)data, (char *)"TierraLog", 9))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"TierraLog", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", TierraLog);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"TierraLog = %d", &TierraLog);
            vqu.type = 'i';
            vqu.i = TierraLog;
            rtncode=1;
            break;
        }
        if (!strncmp((char *)data, (char *)"TierraSleep", 11))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"TierraSleep", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", TierraSleep);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"TierraSleep = %d", &TierraSleep);
            vqu.type = 'i';
            vqu.i = TierraSleep;
            rtncode=1;
            break;
        }
        if (!strncmp((char *)data, (char *)"TierraNice", 10))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"TierraNice", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", TierraNice);
            }
            else if (alterflag)
            {   if (alterflag == 2)
                    sscanf((const char *)data,
                        (const char *)"TierraNice = %d", &TierraNice);
                else
                {   rtncode=0;
                    break;
                }
            }
            vqu.type = 'i';
            vqu.i = TierraNice;
            rtncode=1;
            break;
        }
        break;
    case 'W':
        if (!strncmp((char *)data, (char *)"World", 5))
        {   rtncode = WorldVar(data, alterflag, MonReq);  /* world.c */
            break;
        }
        if (!strncmp((char *)data, (char *)"WatchExe", 8))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"WatchExe", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", WatchExe);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"WatchExe = %d", &WatchExe);
            vqu.type = 'i';
            vqu.i = WatchExe;
            rtncode=1;
            break;
        }
        if (!strncmp((char *)data, (char *)"WatchMov", 8))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"WatchMov", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", WatchMov);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"WatchMov = %d", &WatchMov);
            vqu.type = 'i';
            vqu.i = WatchMov;
            rtncode=1;
            break;
        }
        if (!strncmp((char *)data, (char *)"WatchTem", 8))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"WatchTem", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", WatchTem);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"WatchTem = %d", &WatchTem);
            vqu.type = 'i';
            vqu.i = WatchTem;
            rtncode=1;
            break;
        }
        break;
    case 'X':
        if (!strncmp((char *)data, (char *)"XDRBufMaxSize", 13))
        {   if (MonReq)
            {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"XDRBufMaxSize", TARRAYSIZE(vqu.name));
                tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "%d", XDRBufMaxSize);
            }
            else if (alterflag)
                sscanf((const char *)data,
                    (const char *)"XDRBufMaxSize = %d", &XDRBufMaxSize);
            vqu.type = 'i';
            vqu.i = XDRBufMaxSize;
            rtncode=1;
            break;
        }
        break;
    default:
        if (MonReq)
        {   tstrcpy(((char *)&(vqu.name[0])),
                    (const char *)"----", TARRAYSIZE(vqu.name));
            tsnprintf((char *)(&((vqu.value)[0])), TARRAYSIZE(vqu.value), "0");
        }
        vqu.type = '0';
        rtncode=0;
        break;
    }

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

    return (int8_t)rtncode;
}

/*
 * initialize variables for Tierra
 */
void tieinitvar(void)
{   pos=tielogpos=reaped=ExtractCount=0;
    initrcnttardy();
    TimeStats=InstExe;
    CountMutRate=CountFlaw=CountMovMut=CountJmpSou=0;
    RateMovMut=RateMut=RateFlaw=RateJmpSou=AgeSum=0;
    NumGenDG=BirthNum=DeathNum=RepNum=FecunditySum=0;
    FreeBlocks=FirstOutDisk=FESpeed=1L;
    TimePop=Generations=RepInstEffSum=0.0;
    FecundityAvg=1.0;
    FEDeathNum=DeathNum=FEBirthNum=BirthNum=0L;
    FEEjectToSelf=EjectToSelf=0L;
    RepInstSum=histostrtidx=histoentcnt=histodsplnct=0;
    ShadowUsed=AverageSize=0;
    TierraClock=LastSpeedUpdate=tiestrtme;
    AvgPop=0.0;  /* average population over the last million instructions */
    GenInList=NULL;  /* pointers to soup_in genome names */
    Hist=NULL;  /* pointer to struct for histograms */
    HistSize=0;  /* Num of elements alloced in Hist */
    HistAlocSiz=0;  /* allocated size of Hist array, in bytes */
    HistNStars=(float)0.0;  /* ratio of counts to stars */
    GenInBuf=0;  /* buffer containing soup_in genome names */
    GoDown=0; /* flag to bring system down to defragment memory */
    HistPrint=0;  /* boolean to tell us weather to print hists, to log */
    Nop0=0;   /* instruct num corresponding to nop0 */
    Nop1=1;   /* instruct num corresponding to nop1 */
    NopS=1;   /* Nop0 + Nop1 sum of Nops for template search */
    siz_sl=0; /* allocated size of *sl array */
    sl=NULL;  /* list of unique size classes, number of gts */
    GeneBnkUsage=0;  /* count of gene bank users. */
    EffDaught=0;
    HistSortOrder=0;
    BrkupCou=1;


#ifdef MICRO
    MC_step = -1L;
    soupviewstrt = 0;
    dbgdisptype = 0;
#endif /* MICRO */


#ifdef MEM_PROF
    InitMemProf();
#endif /* MEM_PROF */

#ifdef TIEAUDIO
    LastAudConnProc=tiestrtme;
#endif /* TIEAUDIO */

    enc_size_precomp();
}

/*
 * GetSoup - run startup
 * argc - from program invocation argc
 * argv - from program invocation argv
 */
void GetSoup(int argc, char *argv[])
{   FILE *inf;
    int32_t AlocGenInList=0, AlocGenInBuf=0, feofrtn, svNumCells;
    uint32_t i;

#ifdef SIGBLOCK       
    sigset_t SigSaveSet;  
#endif /* SIGBLOCK */
    char fmtbuf[MAXPRINTFMTSIZ];

#ifdef SIGBLOCK
    TieSignal(SIGPIPE, SIG_IGN);
    TieSignal(SIGHUP, SIG_IGN);
    TieSignal(SIGALRM, SIG_IGN);
#endif /* SIGBLOCK */


#ifdef SIGBLOCK
    TieSignal(SIGINT, T_sig_int);
    TieSignal(SIGUSR1, SIG_IGN);
    TieSignal(SIGUSR2, SIG_IGN);
    TieSignal(SIGHUP, SIG_IGN);
#endif /* SIGBLOCK */

    if (argc > 1)
    {   tsnprintf((char *)(&(soup_fn[0])), TARRAYSIZE(soup_fn), "%s", argv[1]);
    }
    else
    {
        tsnprintf((char *)(&(soup_fn[0])), TARRAYSIZE(soup_fn), "soup_in");
    }
    inf = tfopen((int8_t *)(&(soup_fn[0])), (int8_t *)"r");
    if (inf == NULL)
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "Tierra GetSoup() file %s not opened, exiting\n", soup_fn);
        FEError(-1908, EXIT, WRITE, (char *)(&(Fbuf[0])));
    }
    tfgets(Buff, 84, inf);
    while (1)
    {   if (*Buff != '#' && strlen((const char *)(&(Buff[0]))) > 3 &&
            !GetAVar(Buff, 2, 0, sizeof(Buff)))
        {   *(Buff + 40) = 0;
            tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                "Tierra GetSoup() bad soup_in line: %s\n", Buff);
            FEError(-1909, NOEXIT, NOWRITE, (char *)(&(Fbuf[0])));
        }
        tfgets(Buff, 84, inf);

#ifdef SIGBLOCK
        SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */
        feofrtn=feof(inf);
#ifdef SIGBLOCK
        TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

        if (feofrtn)
            break;
        if((((*Buff)>='0')&&((*Buff)<='9'))||
            (!strncmp((const char *)"space",
                (const char *)(&(Buff[0])), 5))||
            (!strncmp((const char *)"center",
                (const char *)(&(Buff[0])), 6)))
            break;
    }


    Speed=(MinSpeed<ARBLRGSPEED)?ARBLRGSPEED:MinSpeed;
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "%s%s", GenebankPath, "instrec");
    sgfile=tfopen(&(Fbuf[0]), (int8_t *)"w");
    if (sgfile == NULL)
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "instrec file %s not opened, exiting\n", soup_fn);
        FEError(-1916, EXIT, WRITE, (char *)(&(Fbuf[0])));
    }

    tfprintf(sgfile,
        "instruc offset  thrdid  Cpu#  #Cpus  Inst    InstP    RanID\n");
    tfprintf(sgfile, "------- ------- ------- -----");
    tfprintf(sgfile, " ----- ------- ------- ---------- ----- -----\n");

    svNumCells=NumCells;
    NumCells=0;
    if(GeneBnker||ThreadAnalysis)
    {   if(new_soup)
           GeneBnkerOvrd=1;
        OpenGeneBanker();
    }
    else
    {   if(new_soup)
           GeneBnkerOvrd=0;
        CloseGeneBanker();
    }
    NumCells=svNumCells;
    if(ThreadAnalysis)
        ThrdAnaTimeLastOn=tiestrtme;
    if(TierraSleep)
    {   CpuLoadLimitRunTime=(int32_t)(CpuLoadLimitProp*
            ((double)CpuLoadLimitPeriod));
        CpuLoadLimitSleepTime=(int32_t)((1.0-CpuLoadLimitProp)*
            ((double)CpuLoadLimitPeriod));
    }


    if (strncmp((const char *)(&(IMapFile[0])),
        (const char *)"-.map", 5))  /* not the default inst map */
    {   tsnprintf((char *)(&(Buf85b[0])), TARRAYSIZE(Buf85b), "%s%s", GenebankPath, IMapFile);
        GetAMap((int8_t *)(&(Buf85b[0])));
    }
    ExpInit();    /* experiment instructions in the map (experiment.c) */
    MsSeed(&seed);    /* multi-soup: from the run seed (multisoup.c) */
    if (!seed)
    {   seed = (int32_t) tietime(NULL);
        tsrand(seed);
        seed = tlrand();
        if (!new_soup)
        {   tsrand(seed);
            (void)tlrand();    /* draws a number, as V6.02 did */
        }
    }
    if (new_soup)
    {   tsrand(seed);
        (void)tlrand();    /* draws a number, as V6.02 did */
        ExpSeed(seed);     /* the experiment stream (experiment.c, X4) */
        tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "seed = %d\n", seed);
        FEPrintf(MSG_X, PLN_Y, 0, 0, (char *)(&(Fbuf[0])));
        if (NumCells)
        {   GenInList = (int8_t **) tcalloc((uint32_t)
                NumCells, sizeof(int8_t *), 1904);
            AlocGenInList = NumCells * sizeof(int8_t *);
            GenInBuf = (int8_t *) tcalloc((uint32_t)
                NumCells * 30, sizeof(int8_t), 1905);
            AlocGenInBuf = NumCells * 30 * sizeof(int8_t);
            for (i = 0; i < (uint32_t)NumCells; i++)
            {   GenInList[i] = GenInBuf + (i * 30);

#ifdef SIGBLOCK
                SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */
                /* at most 29 characters and the NUL in a 30-byte slot;
                 * V6.02 allowed 30 (Phase 3) */
                tsnprintf(&(fmtbuf[0]), TARRAYSIZE(fmtbuf),"%s%d%s", "%",
                    (30<sizeof(Buff))?29: (int)sizeof(Buff) - 1, "[^\n]");
                sscanf((const char *)(&(Buff[0])),
                    (const char *)(&(fmtbuf[0])), GenInList[i]);
#ifdef SIGBLOCK
                TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

                tfgets(Buff, 84, inf);
            }
        }
    }

    /* allocate arrays */
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
        "sizeof(Instruction)   = %d\n", (int)sizeof(Instruction));
    FEPrintf(MSG_X, PLN_Y, 0, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "sizeof(TCell)   = %d\n", (int)sizeof(TCell));
    FEPrintf(MSG_X, PLN_Y, 0, 0, (char *)(&(Fbuf[0])));
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "sizeof(MemFr) = %d\n", (int)sizeof(MemFr));
    FEPrintf(MSG_X, PLN_Y, 0, 0, (char *)(&(Fbuf[0])));
    if (new_soup)
    {   if (!SoupSize)
            SoupSize=MinSoupSize+((int32_t)                  
                (((MaxSoupSize-MinSoupSize)+1)*tdrand()));
        soup = (HpInst) thcalloc((uint32_t) InstrXdrWrdSize(SoupSize),     
            sizeof(xdrwrd), 1906);
        tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "%d bytes allocated for soup\n",
            (int)(SoupSize * sizeof(Instruction)));
        FEPrintf(MSG_X, PLN_Y, 0, 0, (char *)(&(Fbuf[0])));
        CelArSiz = CellsSize = (int32_t) 16384 / (int32_t) sizeof(TCell);
        NumCelAr = 1;
        if (NumCells > CellsSize - 2)
        {   NumCelAr = (NumCells + 2) / CelArSiz;
            if ((NumCells + 2) % CelArSiz)
                NumCelAr++;
            CellsSize = NumCelAr * CelArSiz;
        }
        cells = (Pcells Fp) tcalloc(NumCelAr, sizeof(Pcells), 1900);
        for (i = 0; i < (uint32_t)NumCelAr; i++)
        {   cells[i] = (Pcells) tcalloc(CelArSiz, sizeof(TCell), 1901);
            InitThrdAnaDat(&(cells[i]->cell_thrdanadat));
        }
        tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "%d bytes allocated for cells\n",
            (int)((CellsSize * sizeof(TCell)) + (NumCelAr * sizeof(TCell))));
        FEPrintf(MSG_X, PLN_Y, 0, 0, (char *)(&(Fbuf[0])));
        TopDummy = &cells[0][0];
        BottomDummy = &cells[0][1];
        FreeMemry = (MemFr Fp) tcalloc(MaxFreeBlocks, sizeof(MemFr), 1907);
        tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "%d bytes allocated for MemFr\n",
            (int)(MaxFreeBlocks * sizeof(MemFr)));
        FEPrintf(MSG_X, PLN_Y, 0, 0, (char *)(&(Fbuf[0])));

        if (!soup || !cells || !FreeMemry)
            FEError(-1910, EXIT, WRITE,
                "Tierra GetSoup() setup malloc error, exiting\n");
        else
        {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                "tsetup: arrays allocated without error\n");
            FEPrintf(MSG_X, PLN_Y, 0, 0, (char *)(&(Fbuf[0])));
        }
    }
    TotFlaw = TotMovMut = TotMut = TotDivMut = TotCroInsSamSiz =
        TotInsIns = TotDelIns = TotCroIns = TotDelSeg = TotInsSeg =
        TotCroSeg = isolate = 0;
    extr.a = extr.i = 0;
    Disturb.m = Disturb.i = 0L;
    if (DivSameGen)
        DivSameSiz = 1;

#ifdef TIEAUDIO
    OpnTieAud();
#endif /* TIEAUDIO */
    if (new_soup)
    {   GetNewSoup();
        AgoraFresh = true;      /* agora.c: not a resumed soup */
    }
    else
        GetOldSoup(inf);
    ToggleLog(TierraLog, &tfp_log, (int8_t *)TIERRALOGNAME, &tielogpos);


#ifdef SIGBLOCK
    TieSignal(SIGIO, TieSigIO);
#ifdef TIEAUDIO
    SetAsyncSkt(audlstnskt);
#endif /* TIEAUDIO */
#endif /* SIGBLOCK */

    nice(TierraNice);
    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "TierraNice = %d\n", TierraNice);
    FEPrintf(MSG_X, PLN_Y, 0, 0, (char *)(&(Fbuf[0])));

    tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),"tsetup: soup gotten\n");
    FEPrintf(MSG_X, PLN_Y, 0, 0, (char *)(&(Fbuf[0])));
    if (SliceStyle == 1)
    {   PhotonSize = (int32_t) strlen((const char *)(&(PhotonWord[0])));
        PhotonTranslate(PhotonInst, PhotonWord);
        slicer = SlicerPhoton;
    }
    else if (SliceStyle == 0)
        slicer = SlicerQueue;
    else      /* default SliceStyle == 2 */
        slicer = RanSlicerQueue;
    if (new_soup)
    {   if (GenInList)
        {   tfree((void *) GenInList, AlocGenInList, 1904);
            GenInList = NULL;
        }
        if (GenInBuf)
        {   tfree((void *) GenInBuf, AlocGenInBuf, 1905);
            GenInBuf = NULL;
        }
    }
    tfclose(inf);



/* added to GetSoup from old tierra.c */


    if (GeneBnker)
        VerifyGB(1,1);
#ifdef MEM_PROF
    if (TierraLog)
        MemStatReport();
#endif /* MEM_PROF */

    FEClrmsg(MSG_Y,
        ((OPSYS == BCDOS) || (OPSYS == DJGPPDOS) ||
            ((OPSYS == AMIGADOS) && (FRONTEND == BASIC))
            || (OPSYS == MACTIE) || (OPSYS == WIN32TIE) ?(int8_t *)
"                       Press Any Key for Menu ...                             "
            :(int8_t *)
"                    Press Interrupt Key for Menu ...                          "
        ));


    new_soup = 0;
}

/*
 * GetNewSoup - startup for new run
 */
void GetNewSoup(void)
{   int32_t i, j, ar = 0, ci = 2, cs, sad = 0, tNumCells = NumCells;
#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

    NumCells=0;
    FreeMemCurrent = SoupSize;
    /* initialize FreeMemry array */
    MemInit();
    /* initialize cells array */
    for (i = 0; i < NumCelAr; i++)
        for (j = 0; j < CelArSiz; j++)
            InitCell(i, j, &cells[i][j]);
    TopDummy->ld = BottomDummy->ld = 1;
    ce = BottomReap = TopReap = &cells[0][2];

    /* read in the cell genotypes */
    for (i = 0; i < tNumCells; i++)
    {   if (!strncmp((const char *)"space",
            (const char *)(GenInList[i]), 5))
        {

#ifdef SIGBLOCK
            SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */
            sscanf((const char *)(GenInList[i]),
                (const char *)"%*s%d", &cs);
#ifdef SIGBLOCK
            TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

            tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                "skipping %d instructions\n", cs);
            FEPrintf(MSG_X, MSG_Y, 0, 0, (char *)(&(Fbuf[0])));
        }
        else if (!strncmp((const char *)"center",
            (const char *)(GenInList[i]), 6))      
        {   cs=SoupSize/2;                                 
            tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "skipping %d instructions\n", cs);
            FEPrintf(MSG_X, MSG_Y, 0, 0, (char *)(&(Fbuf[0])));       
        }
        else
        {

#ifdef SIGBLOCK
            SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */
            sscanf((const char *)(GenInList[i]), "%d", &cs);
#ifdef SIGBLOCK
            TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

            tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                "GetNewSoup: loading %s into cell %d,%d\n",
                GenInList[i], ar, ci);
            FEPrintf(MSG_X, MSG_Y, 0, 0, (char *)(&(Fbuf[0])));
            if (!InjectFromBank(GenInList[i], sad, 0, 1))
            {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf), "injection failure\n");
                FEError(-1912, EXIT, WRITE, (char *)(&(Fbuf[0])));
            }
            ci++;
        }
        if (!(ci % CelArSiz))
        {   ci = 0;
            ar++;
        }
        sad += cs;
    }

    if (GeneBnker)
    {   CalcGBStats(sl, siz_sl);
    }
    else
        CalcSoupStats();
    AdjCtrlVars();
    MaxGenPop.size = 0;
    MaxGenPop.label[0] = '\0';
    MaxGenMem.size = 0;
    MaxGenMem.label[0] = '\0';
}

/*
 * GetOldSoup - resume run
 *
 * inf - pointer to FILE structure of opened soup_in of run to be resumed
 */
void GetOldSoup(FILE *inf)
{
#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet = TSigBlock(SigSet);
#endif /* SIGBLOCK */

    tfgets(Buff, 84, inf);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"AverageSize = %d",
        &AverageSize);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"AvgPop = %lf",
        &AvgPop);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"BrkupCou = %d",
        &BrkupCou);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"BrkupCum = %d",
        &BrkupCum);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"CelArSiz = %d",
        &CelArSiz);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"CellsSize = %d",
        &CellsSize);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"TierraClock = %d",
        &TierraClock);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"CountFlaw = %d",
        &CountFlaw);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"CountJmpSou = %d",
        &CountJmpSou);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"CountMovMut = %d",
        &CountMovMut);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"CountMutRate = %d",
        &CountMutRate);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"debug_switch = %d",
        &debug_switch);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"Disturb.m = %d", &Disturb.m);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"Disturb.i = %d", &Disturb.i);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"ExtractCount = %d",
        &ExtractCount);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"FirstOutDisk = %d",
        &FirstOutDisk);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"FreeBlocks = %d",
        &FreeBlocks);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"FreeMemCurrent = %d",
        &FreeMemCurrent);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"Generations = %lf",
        &Generations);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"InstExe.i = %d", &InstExe.i);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"InstExe.m = %d", &InstExe.m);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"isolate = %d",
        &isolate);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"LastDiv.i = %d", &LastDiv.i);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"LastDiv.m = %d", &LastDiv.m);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"MalLimit = %d",
        &MalLimit);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"NumCelAr = %d",
        &NumCelAr);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"NumGenotypes = %d",
        &NumGenotypes);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"NumSizes = %d",
        &NumSizes);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"Put_limit = %d",
        &Put_limit);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"RandIx1 = %d",
        &RandIx1);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"RandIx2 = %d",
        &RandIx2);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"RandIx3 = %d",
        &RandIx3);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"RateFlaw = %d",
        &RateFlaw);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"RateJmpSou = %d",
        &RateJmpSou);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"RateMovMut = %d",
        &RateMovMut);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"RateMut = %d",
        &RateMut);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"reaped = %d",
        &reaped);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"Search_limit = %d",
        &Search_limit);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"SoupBot = %d",
        &SoupBot);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"SoupTop = %d",
        &SoupTop);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"Speed = %d",
        &Speed);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"BirthNum = %d",
        &BirthNum);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"DeathNum = %d",
        &DeathNum);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"RepNum = %d",
        &RepNum);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"FecunditySum = %d",
        &FecunditySum);

    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"EjectToSelf = %d",
        &EjectToSelf);

    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"RepInstSum = %d",
        &RepInstSum);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"RepInstEffSum = %lf",
        &RepInstEffSum);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"TimePop = %lf",
        &TimePop);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"TimeStats.i = %d", &TimeStats.i);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"TimeStats.m = %d", &TimeStats.m);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"TotFlaw = %d",
        &TotFlaw);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"TotMovMut = %d",
        &TotMovMut);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"TotMut = %d",
        &TotMut);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"TotDivMut = %d",
        &TotDivMut);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"TotCroInsSamSiz = %d",
        &TotCroInsSamSiz);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"TotInsIns = %d",
        &TotInsIns);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"TotDelIns = %d",
        &TotDelIns);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"TotCroIns = %d",
        &TotCroIns);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"TotDelSeg = %d",
        &TotDelSeg);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"TotInsSeg = %d",
        &TotInsSeg);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"TotCroSeg = %d",
        &TotCroSeg);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"filepos = %d",
        &pos);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"tielogpos = %d",
        &tielogpos);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"NumGenDG = %d",
        &NumGenDG);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"MaxPop = %d",
        &MaxPop);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"MaxGenPop.size = %d", &MaxGenPop.size);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"MaxGenPop.label = %s", &(MaxGenPop.label[0]));
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"MaxMemry = %d",
        &MaxMemry);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"MaxGenMem.size = %d", &MaxGenMem.size);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"MaxGenMem.label = %s", &(MaxGenMem.label[0]));
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"RepInst = %d",
        &RepInst);
    tfgets(Buff, 84, inf);
    sscanf((const char *)(&(Buff[0])),
        (const char *)"CpuLoadLimitSleepNow = %d",
        &CpuLoadLimitSleepNow);

    tstrcpy((char *)(&(Buff[0])), (const char *)"core_out", TARRAYSIZE(Buff));

    ReadDynMem();
    ReadGeneBank();


    if (DiskOut)
    {
        if (BrkupSiz)
            tsnprintf((char *)(&(Buff[0])), TARRAYSIZE(Buff),
                "%sbreak.%d", GenebankPath, BrkupCou);
        else
            tsnprintf((char *)(&(Buff[0])), TARRAYSIZE(Buff), "%stierra.run", GenebankPath);
        if ((oufr = tfopen(Buff, (int8_t *)"r+"))== NULL)
        {   oufr = tfopen(Buff, (int8_t *)"w");
            if (oufr == NULL)
            {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                    "Tierra GetOldSoup() 1 file %s not opened, exiting", Buff);
#ifdef SIGBLOCK
                TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
                FEError(-1920, EXIT, WRITE, (char *)(&(Fbuf[0])));
            }
            else
            {   tfclose(oufr);
                oufr = tfopen(&(Buff[0]), (int8_t *)"r+");
                if (oufr == NULL)
                {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                        "Tierra GetOldSoup() 1 file %s not opened, exiting",
                        Buff);
#ifdef SIGBLOCK
                    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
                    FEError(-1915, EXIT, WRITE, (char *)(&(Fbuf[0])));
                }
                else
                {   pos = 0;
                }
            }
        }
        tseek(oufr, pos, SEEK_SET);
    }
#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
}

/*
 * WriteSoup - save run data
 *
 * close_disk 0 = do not close open files
 *            >0 = close open files (used for save before exit)
 */
void WriteSoup(int32_t close_disk)
{   FILE *ouf;
    time_t tp;
    int8_t soupoutf[80];
    /* An error at startup can come here before these files are open
     * (V6.02 crashed on si7; fixed in Phase 3, step 6). */
    if (DiskOut && oufr)
    {   pos = tftell(oufr);
        if (close_disk)
            tfclose(oufr);
    }
    if(TierraLog && tfp_log)
        tielogpos=tftell(tfp_log);
    if (DiskBank)
        SavGeneBank();
    new_soup = 0;

    tsnprintf((char *)(&(soupoutf[0])), TARRAYSIZE(soupoutf), "%ssoup_out", GenebankPath);

    tp = (int32_t) tietime(NULL);
    ouf = tfopen(soupoutf, (int8_t *)"w");
    if (ouf == NULL)
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "Tierra WriteSoup() 0 file %s not opened, exiting", soupoutf);
        FEError(-1921, EXIT, NOWRITE, (char *)(&(Fbuf[0])));
    }
    tfprintf(ouf, "# tierra core:  %s\n", ctime(&tp));
    tfprintf(ouf, "# observational parameters:\n\n");

    tfprintf(ouf, "BrkupSiz = %d\n", BrkupSiz);
    tfprintf(ouf, "CumGeneBnk = %d\n", CumGeneBnk);
    tfprintf(ouf, "debug = %d\n", debug);
    tfprintf(ouf, "DiskBank = %d\n", DiskBank);
    tfprintf(ouf, "DiskOut = %d\n", DiskOut);
    tfprintf(ouf, "FindTimeM = %d\n", FindTimeM);
    tfprintf(ouf, "FindTimeI = %d\n", FindTimeI);
    tfprintf(ouf, "GeneBnker = %d\n", GeneBnker);
    tfprintf(ouf, "DeconstructOn = %d\n", DeconstructOn);
    tfprintf(ouf, "GenebankPath = %s\n", GenebankPath);
    tfprintf(ouf, "hangup = %d\n", hangup);
    tfprintf(ouf, "MaxFreeBlocks = %d\n", MaxFreeBlocks);
    tfprintf(ouf, "SaveFreq = %d\n", SaveFreq);
    tfprintf(ouf, "SavRenewMem = %d\n", SavRenewMem);
    tfprintf(ouf, "SavMinNum = %d\n", SavMinNum);
    tfprintf(ouf, "SavThrMem = %g\n", SavThrMem);
    tfprintf(ouf, "SavThrPop = %g\n", SavThrPop);
    tfprintf(ouf, "TierraLog = %d\n", TierraLog);
    tfprintf(ouf, "WatchExe = %d\n", WatchExe);
    tfprintf(ouf, "WatchMov = %d\n", WatchMov);
    tfprintf(ouf, "WatchTem = %d\n", WatchTem);
    tfprintf(ouf, "TierraNice = %d\n", TierraNice);
    tfprintf(ouf, "MonPort = %hu\n", MonPort);
    tfprintf(ouf, "MigrCtrlPort = %hu\n", MigrCtrlPort);


    tfprintf(ouf, "\n# environmental variables:\n\n");

    tfprintf(ouf, "alive = %d\n", alive);
    tfprintf(ouf, "AliveGen = %d\n", AliveGen);
    tfprintf(ouf, "DistFreq = %f\n", DistFreq);
    tfprintf(ouf, "DistProp = %f\n", DistProp);
    tfprintf(ouf, "DivSameGen = %d\n", DivSameGen);
    tfprintf(ouf, "DivSameSiz = %d\n", DivSameSiz);
    tfprintf(ouf, "DropDead = %d\n", DropDead);
    tfprintf(ouf, "MinSpeed = %d\n", MinSpeed);
    tfprintf(ouf, "EjectRate = %d\n", EjectRate);
    tfprintf(ouf, "GenPerBkgMut = %d\n", GenPerBkgMut);
    tfprintf(ouf, "GenPerFlaw = %d\n", GenPerFlaw);
    tfprintf(ouf, "GenPerMovMut = %d\n", GenPerMovMut);
    tfprintf(ouf, "GenPerDivMut = %d\n", GenPerDivMut);
    tfprintf(ouf, "GenPerCroInsSamSiz = %d\n", GenPerCroInsSamSiz);
    tfprintf(ouf, "GenPerInsIns = %d\n", GenPerInsIns);
    tfprintf(ouf, "GenPerDelIns = %d\n", GenPerDelIns);
    tfprintf(ouf, "GenPerCroIns = %d\n", GenPerCroIns);
    tfprintf(ouf, "GenPerDelSeg = %d\n", GenPerDelSeg);
    tfprintf(ouf, "GenPerInsSeg = %d\n", GenPerInsSeg);
    tfprintf(ouf, "GenPerCroSeg = %d\n", GenPerCroSeg);
    tfprintf(ouf, "MutBitProp = %f\n", MutBitProp);
    tfprintf(ouf, "IMapFile = %s\n", IMapFile);
    tfprintf(ouf, "JmpSouTra = %f\n", JmpSouTra);
    tfprintf(ouf, "JumpTrackProb = %f\n", JumpTrackProb);
    tfprintf(ouf, "LazyTol = %d\n", LazyTol);
    tfprintf(ouf, "MalMode = %d\n", MalMode);
    tfprintf(ouf, "MalReapTol = %d\n", MalReapTol);
    tfprintf(ouf, "MalSamSiz = %d\n", MalSamSiz);
    tfprintf(ouf, "MalTol = %d\n", MalTol);
    tfprintf(ouf, "MateSizeEp = %d\n", MateSizeEp);
    tfprintf(ouf, "MaxCpuPerCell = %d\n", MaxCpuPerCell);
    tfprintf(ouf, "MaxIOBufSiz = %d\n", MaxIOBufSiz);
    tfprintf(ouf, "MaxGetBufSiz = %d\n", MaxGetBufSiz);
    tfprintf(ouf, "MaxPutBufSiz = %d\n", MaxPutBufSiz);
    tfprintf(ouf, "MaxSigBufSiz = %d\n", MaxSigBufSiz);
    tfprintf(ouf, "MaxMalMult = %g\n", MaxMalMult);
    tfprintf(ouf, "MemModeFree = %d\n", MemModeFree);
    tfprintf(ouf, "MemModeMine = %d\n", MemModeMine);
    tfprintf(ouf, "MemModeProt = %d\n", MemModeProt);
    tfprintf(ouf, "MinCellSize = %d\n", MinCellSize);
    tfprintf(ouf, "MinComSizRat = %g\n", MinComSizRat);
    tfprintf(ouf, "LifeCycFrct = %g\n", LifeCycFrct);
    tfprintf(ouf, "MinGenMemSiz = %d\n", MinGenMemSiz);
    tfprintf(ouf, "MinTemplSize = %d\n", MinTemplSize);
    tfprintf(ouf, "MovPropThrDiv = %g\n", MovPropThrDiv);
    tfprintf(ouf, "new_soup = %d\n", new_soup);
    tfprintf(ouf, "NumCells = %d\n", NumCells);
    tfprintf(ouf, "NumCellsMin = %d\n", NumCellsMin);


    tfprintf(ouf, "PhotonPow = %g\n", PhotonPow);
    tfprintf(ouf, "PhotonWidth = %d\n", PhotonWidth);
    tfprintf(ouf, "PhotonWord = %s\n", PhotonWord);
    tfprintf(ouf, "PutLimit = %g\n", PutLimit);
    tfprintf(ouf, "ReapRndProp = %g\n", ReapRndProp);
    tfprintf(ouf, "SearchLimit = %g\n", SearchLimit);
    tfprintf(ouf, "AbsSearchLimit = %d\n", AbsSearchLimit);
    tfprintf(ouf, "seed = %d\n", seed);
    tfprintf(ouf, "SizDepSlice = %d\n", SizDepSlice);
    tfprintf(ouf, "SlicePow = %g\n", SlicePow);
    tfprintf(ouf, "SliceSize = %d\n", SliceSize);
    tfprintf(ouf, "SliceStyle = %d\n", SliceStyle);
    tfprintf(ouf, "SlicFixFrac = %g\n", SlicFixFrac);
    tfprintf(ouf, "SlicRanFrac = %g\n", SlicRanFrac);
    tfprintf(ouf, "SpeedUpdate = %d\n", SpeedUpdate);
    tfprintf(ouf, "StrictIP = %d\n", StrictIP);
    tfprintf(ouf, "TierraSleep = %d\n", TierraSleep);
    tfprintf(ouf, "MinSoupSize = %d\n", MinSoupSize);
    tfprintf(ouf, "MaxSoupSize = %d\n", MaxSoupSize);
    tfprintf(ouf, "ThrdAnaMaxFec = %d\n", ThrdAnaMaxFec);
    tfprintf(ouf, "ThrdAnaStop = %d\n", ThrdAnaStop);
    tfprintf(ouf, "ThrdAnaTrmCode = %d\n", ThrdAnaTrmCode);
    tfprintf(ouf, "ThrdAnaPartSave = %d\n", ThrdAnaPartSave);
    tfprintf(ouf, "ThreadAnalysis = %d\n", ThreadAnalysis);
    tfprintf(ouf, "SplitTissueAna = %d\n", SplitTissueAna);
    tfprintf(ouf, "SouUpdTrk = %d\n", SouUpdTrk);
    tfprintf(ouf, "DeadMemInit = %d\n", DeadMemInit);
    tfprintf(ouf, "SoupSize = %d\n", SoupSize);
    WorldWriteVars(ouf);    /* world.c: only with world W on */
    EcoWriteVars(ouf);      /* ecology.c: only with E on */
    NnxWriteVars(ouf);      /* s1nn.c: only with nnx in the map */
#ifdef TIEAUDIO
    tfprintf(ouf, "AudioPopThresh = %d\n", AudioPopThresh);
    tfprintf(ouf, "AudioPort = %d\n", AudioPort);
#endif /* TIEAUDIO */
 


#ifdef TIEAUDIO
    tfprintf(ouf, "AudConnProcFreq = %d\n", AudConnProcFreq);
#endif /* TIEAUDIO */

    tfprintf(ouf, "DistNext.m = %d\n", DistNext.m);
    tfprintf(ouf, "DistNext.i = %d\n", DistNext.i);

    tfprintf(ouf, "\n0 to stop GetAVar\n\n");
    /* end soup_in variables */

    tfprintf(ouf, "AverageSize = %d\n", AverageSize);
    tfprintf(ouf, "AvgPop = %f\n", AvgPop);
    tfprintf(ouf, "BrkupCou = %d\n", BrkupCou);
    tfprintf(ouf, "BrkupCum = %d\n", BrkupCum);
    tfprintf(ouf, "CelArSiz = %d\n", CelArSiz);
    tfprintf(ouf, "CellsSize = %d\n", CellsSize);
    tfprintf(ouf, "TierraClock = %d\n", TierraClock);
    tfprintf(ouf, "CountFlaw = %d\n", CountFlaw);
    tfprintf(ouf, "CountJmpSou = %d\n", CountJmpSou);
    tfprintf(ouf, "CountMovMut = %d\n", CountMovMut);
    tfprintf(ouf, "CountMutRate = %d\n", CountMutRate);
    tfprintf(ouf, "debug_switch = %d\n", debug_switch);
    tfprintf(ouf, "Disturb.m = %d\n", Disturb.m);
    tfprintf(ouf, "Disturb.i = %d\n", Disturb.i);
    tfprintf(ouf, "ExtractCount = %d\n", ExtractCount);
    tfprintf(ouf, "FirstOutDisk = %d\n", FirstOutDisk);
    tfprintf(ouf, "FreeBlocks = %d\n", FreeBlocks);
    tfprintf(ouf, "FreeMemCurrent = %d\n", FreeMemCurrent);
    tfprintf(ouf, "Generations = %f\n", Generations);
    tfprintf(ouf, "InstExe.i = %d\n", InstExe.i);
    tfprintf(ouf, "InstExe.m = %d\n", InstExe.m);
    tfprintf(ouf, "isolate = %d\n", isolate);
    tfprintf(ouf, "LastDiv.i = %d\n", LastDiv.i);
    tfprintf(ouf, "LastDiv.m = %d\n", LastDiv.m);
    tfprintf(ouf, "MalLimit = %d\n", MalLimit);
    tfprintf(ouf, "NumCelAr = %d\n", NumCelAr);
    tfprintf(ouf, "NumGenotypes = %d\n", NumGenotypes);
    tfprintf(ouf, "NumSizes = %d\n", NumSizes);
    tfprintf(ouf, "Put_limit = %d\n", Put_limit);
    tfprintf(ouf, "RandIx1 = %d\n", RandIx1);
    tfprintf(ouf, "RandIx2 = %d\n", RandIx2);
    tfprintf(ouf, "RandIx3 = %d\n", RandIx3);
    tfprintf(ouf, "RateFlaw = %d\n", RateFlaw);
    tfprintf(ouf, "RateJmpSou = %d\n", RateJmpSou);
    tfprintf(ouf, "RateMovMut = %d\n", RateMovMut);
    tfprintf(ouf, "RateMut = %d\n", RateMut);
    tfprintf(ouf, "reaped = %d\n", reaped);
    tfprintf(ouf, "Search_limit = %d\n", Search_limit);
    tfprintf(ouf, "SoupBot = %d\n", SoupBot);
    tfprintf(ouf, "SoupTop = %d\n", SoupTop);
    tfprintf(ouf, "Speed = %d\n", Speed);
    tfprintf(ouf, "BirthNum = %d\n", BirthNum);
    tfprintf(ouf, "DeathNum = %d\n", DeathNum);
    tfprintf(ouf, "RepNum = %d\n", RepNum);
    tfprintf(ouf, "FecunditySum = %d\n", FecunditySum);

    tfprintf(ouf, "EjectToSelf = %d\n", EjectToSelf);

    tfprintf(ouf, "RepInstSum = %d\n", RepInstSum);
    tfprintf(ouf, "RepInstEffSum = %f\n", RepInstEffSum);
    tfprintf(ouf, "TimePop = %f\n", TimePop);
    tfprintf(ouf, "TimeStats.i = %d\n", TimeStats.i);
    tfprintf(ouf, "TimeStats.m = %d\n", TimeStats.m);
    tfprintf(ouf, "TotFlaw = %d\n", TotFlaw);
    tfprintf(ouf, "TotMovMut = %d\n", TotMovMut);
    tfprintf(ouf, "TotMut = %d\n", TotMut);
    tfprintf(ouf, "TotDivMut = %d\n", TotDivMut);
    tfprintf(ouf, "TotCroInsSamSiz = %d\n", TotCroInsSamSiz);
    tfprintf(ouf, "TotInsIns = %d\n", TotInsIns);
    tfprintf(ouf, "TotDelIns = %d\n", TotDelIns);
    tfprintf(ouf, "TotCroIns = %d\n", TotCroIns);
    tfprintf(ouf, "TotDelSeg = %d\n", TotDelSeg);
    tfprintf(ouf, "TotInsSeg = %d\n", TotInsSeg);
    tfprintf(ouf, "TotCroSeg = %d\n", TotCroSeg);
    tfprintf(ouf, "filepos = %d\n", pos);
    tfprintf(ouf, "tielogpos = %d\n", tielogpos);
    tfprintf(ouf, "NumGenDG = %d\n", NumGenDG);
    tfprintf(ouf, "MaxPop = %d\n", MaxPop);
    tfprintf(ouf, "MaxGenPop.size = %d\n", MaxGenPop.size);
    tfprintf(ouf, "MaxGenPop.label = %-3s\n", MaxGenPop.label);
    tfprintf(ouf, "MaxMemry = %d\n", MaxMemry);
    tfprintf(ouf, "MaxGenMem.size = %d\n", MaxGenMem.size);
    tfprintf(ouf, "MaxGenMem.label = %-3s\n", MaxGenMem.label);
    tfprintf(ouf, "RepInst = %d\n", RepInst);
    tfprintf(ouf, "CpuLoadLimitSleepNow = %d\n", CpuLoadLimitSleepNow);
    tfprintf(ouf, "CpuLoadLimitProp = %g\n", CpuLoadLimitProp);
    tfprintf(ouf, "CpuLoadLimitPeriod = %d\n", CpuLoadLimitPeriod);
    tfprintf(ouf, "CpuLoadLimitPeriod = %d\n", CpuLoadLimitPeriod);

    tfclose(ouf);

    SavDynMem();

#ifdef MEM_PROF
    if (TierraLog)
        MemStatReport();
#endif /* MEM_PROF */
}

/*
 * SavDynMem - build core_out file - called from WriteSoup
 *             (the format is in checkpoint.c)
 */
void SavDynMem(void)
{   tsnprintf((char *)(&(corefile[0])), TARRAYSIZE(corefile), "%score_out", GenebankPath);
    CheckpointWrite((const char *)(&(corefile[0])));
}

/*
 * ReadDynMem - read core_out file for run resume - called by GetOldSoup
 *              and after every save (the format is in checkpoint.c)
 */
void ReadDynMem(void)
{   tsnprintf((char *)(&(corefile[0])), TARRAYSIZE(corefile), "%score_out", GenebankPath);
    CheckpointRead((const char *)(&(corefile[0])));
}

/*
 * ReadGeneBank - load rambank from gene bank archives for run resume
 *                called from GetOldSoup
 */
void ReadGeneBank(void)
{
#ifdef ERRORTIE
    int32_t tgi;
#endif /* ERRORTIE */
    int32_t si, ar, ci, oNumGenotypes, oNumSizes;
    Pcells cr;                  /* cell to be read */
    int32_t old_hash, old_gi, gi, flag, old_origgi;
    Dem origdemo;

    oNumGenotypes = NumGenotypes;
    NumGenotypes = 0;
    oNumSizes = NumSizes;
    NumSizes = 0;
    for (ar = 0; ar < NumCelAr; ar++)
        for (ci = 0; ci < CelArSiz; ci++)
        {   cr = &cells[ar][ci];
            if (!cr->ld || (ar == 0 && ci < 2))
                continue;
            cr->d.genome = soup + cr->mm.p;
            if (EcoIsArt(cr))       /* ecology E: not in the genebank */
                continue;
            if (!GeneBnker)
                continue;
            old_hash = cr->d.hash;
            old_gi = cr->d.gi;
            old_origgi = cr->d.origgi;
            cr->d.hash = Hash(cr->d.mg.s, cr->d.genome + cr->d.mg.p);
            if (DiskBank)
                flag = 15;
            else
                flag = 0;  /* check .gen & .tmp files */
            CheckGenotype(&(cr->d), flag, &siz_sl, &sl);

            if(old_gi!=old_origgi)
            {   if(DiskBank)
                {   memset((char *)(&origdemo), 0, sizeof(Dem));
                    origdemo.gen.size=cr->d.gen.size;
                    origdemo.gi=cr->d.origgi;
                    CheckGenotype(&origdemo, flag, &siz_sl, &sl);
                    cr->d.origgi=origdemo.gi;
                }
                else
                    cr->d.origgi=cr->d.gi;
            }
            else
                cr->d.origgi=cr->d.gi;

#ifdef ERRORTIE    /* and preserve bit 1 */
            if (cr->d.hash != old_hash)
            {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "ReadGeneBank: (hash on disk = %d) != (computed hash = %d)\n",
                    old_hash, cr->d.hash);
                FEError(-1927, EXIT, WRITE, (char *)(&(Fbuf[0])));
            }
            if (DiskBank && (cr->d.gi != (tgi = Lbl2Int(cr->d.gen.label))))
            {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "ReadGeneBank(): cr->d.gen.label = %s = %d, cr->d.gi = %hd\n",
                    cr->d.gen.label, tgi, cr->d.gi);
                FEError(-1928, EXIT, WRITE, (char *)(&(Fbuf[0])));
            }
            if (DiskBank && (old_gi != cr->d.gi))
            {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                    "ReadGeneBank(): cr->d.gi = %hd, gi from disk = %hd\n",
                    cr->d.gi, old_gi);
                FEError(-1929, EXIT, WRITE, (char *)(&(Fbuf[0])));
            }
#endif /* ERRORTIE */
            gi = cr->d.gi;
            si = cr->d.gen.size;
            tstrcpy((char *)(&(cr->d.gen.label[0])),
                (const char *)Int2Lbl(gi), TARRAYSIZE(cr->d.gen.label));
            if (!sl[si]->g[gi]->pop)
            {   NumGenotypes++;
                sl[si]->num_g++;

                /* update size class average */
                /* reproduction efficiency */
                /* daughter 1 */
                if (sl[si]->g[gi]->d1.instP)
                {   if (sl[si]->g[gi]->d1.mov_daught)
                    {   sl[si]->AvgRpdEff[0] = (((sl[si]->AvgRpdEff[0]) *
                            ((double) (sl[si]->AvgEffCnt[0]))) +
                            (((double) (sl[si]->g[gi]->d1.instP)) /
                            ((double) (sl[si]->g[gi]->d1.mov_daught)))) /
                            ((double) ((sl[si]->AvgEffCnt[0]) + 1));
                        (sl[si]->AvgEffCnt[0])++;
                    }
                }
                /* daughter 2 */
                if (sl[si]->g[gi]->d2.instP)
                {   if (sl[si]->g[gi]->d2.mov_daught)
                    {   sl[si]->AvgRpdEff[1] = (((sl[si]->AvgRpdEff[1]) *
                            ((double) (sl[si]->AvgEffCnt[1]))) +
                            (((double) (sl[si]->g[gi]->d2.instP)) /
                            ((double) (sl[si]->g[gi]->d2.mov_daught)))) /
                            ((double) ((sl[si]->AvgEffCnt[1]) + 1));
                        (sl[si]->AvgEffCnt[1])++;
                    }
                }
            }
            (sl[si]->g[gi]->pop)++;
            (sl[si]->g[cr->d.origgi]->origpop)++;
            if (!sl[si]->num_c)
                NumSizes++;
            sl[si]->num_c++;
        }
    if (!GeneBnker)
        return;
#ifdef ERRORTIE
    if (oNumGenotypes && oNumGenotypes != NumGenotypes)
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
    "Tierra ReadGeneBank() error: oNumGenotypes = %d  NumGenotypes = %d\n",
            oNumGenotypes, NumGenotypes);
        FEError(-1930, EXIT, WRITE, (char *)(&(Fbuf[0])));
    }
    if (oNumSizes && oNumSizes != NumSizes)
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "Tierra ReadGeneBank() error: oNumSizes = %d  NumSizes = %d\n",
            oNumSizes, NumSizes);
        FEError(-1931, EXIT, WRITE, (char *)(&(Fbuf[0])));
    }
#endif /* ERRORTIE */
    /* the .gen index rounds MaxPropPop and MaxPropInst; the checkpoint
     * has them in full precision (K2) */
    CheckpointStats();
}

/*
 * SavGeneBank - save rambank contents for later run resumption
 *               called from WriteSoup
 *
 * description
 *
 * Returns:
 */
void SavGeneBank(void)
{   int32_t si, gi;
    int8_t path[80], tpath[80];
    GList *tgl;
    FILE *fp, *tf;
    head_t head, thead;
    indx_t *indx, *tindx;
    TmpList tmpt;

    tmpt.n = 0;
    tmpt.l = NULL;
    if (tmpl.n)
    {   tmpt.n = tmpl.n;
        tmpt.l = (int32_t *) tcalloc(tmpt.n, sizeof(int32_t), 1406);
        for (si = 0; si < tmpt.n; si++)
            tmpt.l[si] = tmpl.l[si];
    }
    for (si = 0; si < siz_sl; si++)
    {   if (!sl[si] || !sl[si]->num_c)
            continue;
        tsnprintf((char *)(&(tpath[0])), TARRAYSIZE(tpath), "%s%.4d.tmp", GenebankPath, si);
        tsnprintf((char *)(&(path[0])), TARRAYSIZE(path), "%s%.4d.gen", GenebankPath, si);
        if (tmpl.n)
            TmplRem(si, &tmpl);
        if (tmpt.n)
            TmplRem(si, &tmpt);
        fp = open_ar(path, si, -1);
        tf = open_ar(tpath, si, 1);
        head = read_head(fp);
        thead = read_head(tf);
        indx = read_indx(fp, &head);
        tindx = read_indx(tf, &thead);
        /* for each genotype of this size */
        for (gi = 0; gi < sl[si]->a_num; gi++)
        {   if(!TNULL((tgl=sl[si]->g[gi])))
            {   if (IsBit(tgl->bits, 0))  /* if permanent genotype name */
                    add_gen(fp, &head, &indx, tgl);
                else if((tgl->pop)||(tgl->origpop))
                    add_gen(tf, &thead, &tindx, tgl);
            }
        }
        tfclose(fp);
        tfclose(tf);
        if (!head.n)
            tunlink(path);
        if (!thead.n)
            tunlink(tpath);
        else
            TmplAdd(si, &tmpl);
        if (indx)
        {   thfree((void *) indx, head.n_alloc * sizeof(indx_t), 600);
            indx = NULL;
        }
        if (tindx)
        {   thfree((void *) tindx, thead.n_alloc * sizeof(indx_t), 600);
            tindx = NULL;
        }
    }
    if(!DiskBank)
        if (tmpt.n)
        {   for (si = 0; si < tmpt.n; si++)
            {   tsnprintf((char *)(&(tpath[0])), TARRAYSIZE(tpath), "%s%.4d.tmp",
                    GenebankPath, tmpt.l[si]);
                tunlink(tpath);
            }
            tfree(tmpt.l, tmpt.n * sizeof(int32_t), 1406);
            tmpt.l = NULL;
            tmpt.n = 0;
        }
}

/*
 * InitCell - initialize data structures for new cell
 *
 * ar, ci - coordinates of cell array element
 *          corresponding to cell to be initialized
 * cp - pointer to cell array element
 */
void InitCell(int32_t ar, int32_t ci, Pcells cp)
{   int32_t i;
#ifdef SHADOW
    int32_t j;
#endif /* SHADOW */

    FreeThrdAnaDatCell(cp);
    if (cp->c.sy.sy)
    {   tfree((void *) (cp->c.sy.sy), cp->c.sy.n * sizeof(Sync), 707);
        cp->c.sy.sy = NULL;
    }
    if (cp->c.ar)
    {   tfree((void *) (cp->c.ar), cp->c.n * sizeof(Cpu), 1902);
        cp->c.ar = NULL;
    }
    if (cp->c.sig.sig)
    {   tfree((void *) (cp->c.sig.sig), cp->c.sig.siz * sizeof(int8_t), 706);
        cp->c.sig.siz = 0;
        cp->c.sig.sig = NULL;
    }
#ifdef IO
    FreePGbf(&(cp->c.pg.pgb_put));
    FreePGbf(&(cp->c.pg.pgb_get));
#endif /* IO */
    memset(cp, 0, sizeof(TCell));
    InitThrdAnaDat(&(cp->cell_thrdanadat));
    tstrcpy((char *)(&(cp->d.gen.label[0])),(const char *)"---", TARRAYSIZE(cp->d.gen.label));
    tstrcpy((char *)(&(cp->d.parent.label[0])),(const char *)"---", TARRAYSIZE(cp->d.parent.label));
    cp->d.RanID = EcoQuiet ? 0 : tintrand();   /* ecology E: artifacts */
    cp->d.origgi = cp->d.gi = (int32_t) -1L;  /* index to genome in bank */
    cp->d.ploidy = (int8_t) PLOIDY;  /* how many tracks */
    cp->q.htis.a = (uint32_t)ar;
    cp->q.htis.i = (uint32_t)ci;
    cp->d.ne = cp->q.n_time = cp->q.p_time = cp->q.n_reap
        = cp->q.p_reap = cp->q.htis;
    cp->c.n = PLOIDY;
    cp->c.threadct=0;
    cp->c.ar = (Cpu *) tcalloc(cp->c.n, sizeof(Cpu), 1902);
    for (i = 0; i < cp->c.n; i++)
    {   cp->c.ar[i].sp = (int32_t) STACK_SIZE - 1;
        cp->c.ar[i].sy.G = -1;
        if (IDregs.Se.n)
            cp->c.ar[i].cf.Se.i = IDregs.Se.r[0];
        if (IDregs.De.n)
            cp->c.ar[i].cf.De.i = IDregs.De.r[0];
        if (IDregs.So.n)
            cp->c.ar[i].cf.So.i = IDregs.So.r[0];
#ifdef SHADOW
        for (j = 0; j < NUMREG; j++)
            cp->c.ar[i].re[NUMREG + j] = j;
#endif /* SHADOW */
        InitCpu(&(cp->c.ar[i]));
    }
    cp->c.c = &(cp->c.ar[0]);
    HostMapQueue(cp, false);    /* a new cell owns nothing (hostmap.c) */
    MsCellInit(cp);             /* no node cursor, no ping (multisoup.c) */
}

void InitCpu(Cpu *cpu)
{   cpu->threadid      = -1;
    cpu->parthrdid     = -1;
    cpu->prvgene       = -1;
    cpu->curgene       = -1;
    cpu->cpu_crcalvlid = -1;
    cpu->calltcmpstr   = -1;
}

/*
 * FreeDynMem - free memory allocated for structures kept in core_out
 *
 * description
 *
 * Returns:
 */
void FreeDynMem(void)
{  int32_t i, j;
   Pcells cp;

    HostMapFree();    /* hostmap.c (Phase 3b) */
    FreeGB(&sl, &siz_sl);
    if (soup)
    {   thfree((void *) soup,InstrXdrWrdSize(SoupSize)*sizeof(xdrwrd),1906);
        soup = NULL;
    }
    for (i = 0; i < NumCelAr; i++)
    {   if (cells[i])
        {   for (j = 0; j < CelArSiz; j++)
            {   cp = &cells[i][j];
                if (cp->c.sy.sy)
                {   tfree((void *) (cp->c.sy.sy),
                        cp->c.sy.n * sizeof(Sync), 707);
                    cp->c.sy.sy = NULL;
                }
                FreeThrdAnaDatCell(cp);
                if (cp->c.ar)
                {   tfree((void *) (cp->c.ar), cp->c.n * sizeof(Cpu), 1902);
                    cp->c.ar = NULL;
                }
                if (cp->c.sig.sig)
                {   tfree((void *) (cp->c.sig.sig),
                        cp->c.sig.siz * sizeof(int8_t), 706);
                    cp->c.sig.siz = 0;
                    cp->c.sig.sig = NULL;
                }
#ifdef IO
                FreePGbf(&(cp->c.pg.pgb_put));
                FreePGbf(&(cp->c.pg.pgb_get));
#endif /* IO */

#ifdef EXEINSTSIZTIMSLC
                FreeCellGenBits(cp);
#endif /* EXEINSTSIZTIMSLC */
            }
            tfree((void *) cells[i], CelArSiz * sizeof(TCell), 1901);
            cells[i] = NULL;
        }
    }
    if (cells)
    {   tfree((void *) cells, NumCelAr * sizeof(Pcells), 1900);
        cells = NULL;
    }
    if (FreeMemry)
    {   tfree((void *) FreeMemry, MaxFreeBlocks * sizeof(MemFr), 1907);
        FreeMemry = NULL;
    }
    if (tmpl.n)
    {   tfree(tmpl.l, tmpl.n * sizeof(int32_t), 1406);
        tmpl.l = NULL;
        tmpl.n = 0;
    }
}
