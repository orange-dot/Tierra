/* @(#)portable.c 1.13 1/13/95 */
/* portable.c 30-3-98 conditionally compiled functions for portability */
/* Tierra Simulator V5.0: Copyright (c) 1991 - 1998 */
/* Tom Ray & Virtual Life */
/* MemProf labels: #12XX, in use: 1200 */
/* FEError labels: #12XX, in use: 1201-1215 */

#include "license.h"
#include "tierra.h"
#include "globals.h"
#ifdef TIEAUDIO
#include "tieaudsrv.h"
#endif /* TIEAUDIO */

#define MaxSizeT (((unsigned int) (~0)) - 1)
#ifdef SETENDIAN
static int32_t SetEndianType (void);
#endif /* SETENDIAN */


#ifdef POSIX
#include <sys/utsname.h>
#endif /* POSIX */







#ifdef TIERRA
#ifdef MEM_PROF

/*
 * MemStats - update memory profile statistics structure 
 *            due to allocate or free
 *
 * label - arbitrary label for this kind of allocation
 * af    - 1 = allocation, 0 = free
 * size  - size in bytes of this transaction (always positive)
 *
 * Returns:
 */
void MemStats(label, af, size)
    int32_t label; /* arbitrary label for this kind of allocation */
    int32_t af;    /* 1 = allocation, 0 = free */
    int32_t size;  /* size in bytes of this transaction (always positive) */
{   int32_t i;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet = TSigBlock(SigSet);
#endif /* SIGBLOCK */

    for (i = 0; i < MemStat.AlocSiz; i++)
        if (label == MemStat.mpa[i].label)
            break;
    if (i == MemStat.AlocSiz)
    {   if (!af)
        {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "Tierra MemStats(): af zero for new label %d (free before alloc)",
                label);
            porterrmsg(1205,(char *)(&(Fbuf[0])),1);

        }
        MemStat.mpa = (MemProf *) realloc(MemStat.mpa,
            (MemStat.AlocSiz + 1) * sizeof(MemProf));

        MemStat.AlocSiz++;
        MemStat.TotNumAloc++;
        MemStat.DynMemUse += sizeof(MemProf);

        MemStat.mpa[0].num++;
        MemStat.mpa[0].siz += sizeof(MemProf);

        MemStat.mpa[i].label = label;
        MemStat.mpa[i].num = 1;
        MemStat.mpa[i].siz = size;
    }
    else
    {   MemStat.mpa[i].num += af ? 1 : -1;
        MemStat.mpa[i].siz += af ? size : -size;
    }
    MemStat.TotNumAloc += af ? 1 : -1;
    MemStat.DynMemUse += af ? size : -size;

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
}

/*
 * InitMemProf - initialize memory profile statistics structure
 *
 * Returns:
 */
void InitMemProf()
{
#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet = TSigBlock(SigSet);
#endif /* SIGBLOCK */

    MemStat.mpa = (MemProf *) calloc(1, sizeof(MemProf));
    MemStat.mpa[0].label = 1200;
    MemStat.mpa[0].num = 1;
    MemStat.mpa[0].siz = MemStat.DynMemUse = sizeof(MemProf);
    MemStat.AlocSiz = MemStat.TotNumAloc = 1;

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
}

/*
 * MemStatReport - list contents of memory profile statistics structure
 *                 to Tierra log file
 *
 * Returns:
 */
void MemStatReport()
{   int32_t i, SumNum = 0, SumSiz = 0;

    tfprintf(tfp_log, "\n     label      number        size\n\n");
    for (i = 0; i < MemStat.AlocSiz; i++)
    {   tfprintf(tfp_log, "%10d  %10d  %10d\n",
            MemStat.mpa[i].label, MemStat.mpa[i].num, MemStat.mpa[i].siz);
        SumNum += MemStat.mpa[i].num;
        SumSiz += MemStat.mpa[i].siz;
    }
    tfprintf(tfp_log, "\n      Sums: %10d  %10d\n", SumNum, SumSiz);
    tfprintf(tfp_log, "TotNumAloc: %10d  %10d: DynMemUse\n\n",
        MemStat.TotNumAloc, MemStat.DynMemUse);
}

/*
 * FreeMemProf - free memory profile statistics structure
 *
 * Returns:
 */
void FreeMemProf()
{
#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet = TSigBlock(SigSet);
#endif /* SIGBLOCK */

    free(MemStat.mpa);
    memset(&MemStat, 0, sizeof(MemProfStat));

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
}

void MemStatCleanUp()
{   MemProf *mpa;
    int32_t i;

#ifdef SIGBLOCK
     sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet = TSigBlock(SigSet);
#endif /* SIGBLOCK */

    mpa = (MemProf *) calloc(MemStat.AlocSiz, sizeof(MemProf));
    for (i = 0; i < MemStat.AlocSiz; i++)
        mpa[i] = MemStat.mpa[i];
    free(MemStat.mpa);
    MemStat.mpa = mpa;

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
}

#endif /* MEM_PROF */





#ifdef POSIX
/* GDJ1: gethostname and getdomainname don't seem to be POSIX although
 * ISO/IEC 9445-1:1990 supposedly mentions them (according to the man page).
 * They are only given prototypes for the linux C library if 
 * __USE_BSD is defined
 * so here are POSIX compliant definitions
 */
int getdomainname(char *name, size_t len)
{   struct utsname buf;
    if (uname(&buf))
    {   perror("getdomainname");
        exit(-1);
    }
    strncpy(name, buf.domainname, len);
    return 0;
}
#endif /* POSIX */


void ToggleLog(int32_t logflag, FILE **loghandle, int8_t *logname, int32_t *logfilpsn)
{   int8_t TierraLogFile[80];

    if(logflag)
    {   if(!(*loghandle))
        {   tsnprintf((char *)(&(TierraLogFile[0])), TARRAYSIZE(TierraLogFile),
                "%s%s", GenebankPath, logname);
            if(new_soup)
            {   if(((*loghandle)=tfopen(&(
                    TierraLogFile[0]),(int8_t *)"a")))
                    (*logfilpsn)=tftell(*loghandle);
            }
            else
            {   if(((*loghandle)=tfopen(
                    &(TierraLogFile[0]),(int8_t *)"r+")))
                    tseek((*loghandle), (*logfilpsn), SEEK_SET);
                else
                {   (*loghandle)=tfopen(&(
                        TierraLogFile[0]),(int8_t *)"w");
                    (*logfilpsn)=0;
                }
            }
            if(!(*loghandle))
            {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                    "Tierra ToggleLog() Problem opening - %s",
                    logname);
                porterrmsg(1206,(char *)(&(Fbuf[0])),1);
            }
        }
    }
    else
        if(*loghandle)
        {   (*logfilpsn)=tftell(*loghandle);
            tfclose(*loghandle);
            (*loghandle)=NULL;
        }
}

/*
 * TierraExit - clean up and exit Tierra
 *
 * status - Tierra exit status for exit() system call
 *
 */
void TierraExit(int status)
{
#ifdef SIGBLOCK
    TieSignal(SIGIO, SIG_IGN);
#endif /* SIGBLOCK */

    if(GeneBnker)
        ChangeGeneBnker(0);
    FreeAMap();
    FreeDynMem();



    if (tfp_log)
    {
#ifdef MEM_PROF
        MemStatReport();
        FreeMemProf();
#endif /* MEM_PROF */
        tfclose(tfp_log);
        tfp_log=NULL;
    }

#ifdef TIEAUDIO
#ifdef TIEAUDMP
    ClsTieAudDmp();
#endif /* TIEAUDMP */
    ClsTieAud();
#endif /* TIEAUDIO */

    exit(status);
}

/*
 * TieSleep - Tierra sleep function - allows interruption by keyboard,
 *            beagle, and Win32 activity monitor
 * starttime - sleep start time
 * sleepintrvl - length of sleep time in seconds
 */
void TieSleep(time_t (*starttime) (void), int32_t sleepintrvl)
{   time_t strttme=0;
    [[maybe_unused]] int32_t sleptflag;


    sleptflag=0;
    if(sleepintrvl)
    {   if(!starttime)
            strttme=tietime(NULL);

        while(!KEYHIT())
        {
            if(starttime)
                strttme=(*starttime)();
            if(((tietime(NULL)-strttme)<sleepintrvl)&&
                (strttme>tiestrtme))
            {

                sleep(1);

                sleptflag=1;

            }
            else
                break;
        }
    }
}

/*
 * initialize variables
 */
void initvar(void)
{


#ifdef TIERRA
    tieinitvar();
    CpuLoadLimitSleepNow=0;
#endif /* TIERRA */

    NumCells=SoupSize=InstExe.i=InstExe.m=0;
#ifdef SETENDIAN
    EndianType=SetEndianType();
#endif /* SETENDIAN */
    AgeAvg=0;
    tfp_log=NULL; /* file pointer for log */
    TC_Menu = 0;  /* flag unix sigint, to do a menu */

    FE_DV_Mode=0;

}

#ifdef SETENDIAN
/*
 * SetEndianType - determine processor integer byte order
 *
 * Returns : 0 = big endian (ex. Amiga, SGI, Sun)
 *           1 = little endian (ex Intel, DEC VAX, Alpha)
 */
static int32_t SetEndianType()
{   int a=1;
    return (((char*)(&a))[0])?0:1;
}
#endif /* SETENDIAN */

/*
 * SubEvent - result=event1-event2
 *
 * event1 - pointer to Event structure
 * event2 - pointer to Event structure
 * result - pointer to Event structure
 *
 * Returns: *(result)=event1-event2
 *          also scalar of event1-event2
 */
/* subtract e2 from e1 */
int32_t SubEvent(Event *event1, Event *event2, Event *result)
{   result->m = event1->m - event2->m;
    result->m += (event1->i - event2->i) / 1000000L;
    result->i = (event1->i - event2->i) % 1000000L;
    if (result->m <= 0)
        return result->i + (result->m * 1000000L);
    if (result->i < 0)
    {   --result->m;
        result->i += 1000000L;
    }
    return result->i + (result->m * 1000000L);
}

/*
 * AddEvent - result=event1+event2
 *
 * event1 - pointer to Event structure
 * event2 - pointer to Event structure
 * result - pointer to Event structure
 *
 * Returns: *(result)=event1+event2
 *          also scalar of event1+event2
 */
int32_t AddEvent(Event *event1, Event *event2, Event *result) /* add e2 to e1 */
{   result->m = event1->m + event2->m;
    result->m += (event1->i + event2->i) / 1000000L;
    result->i = (event1->i + event2->i) % 1000000L;
    return result->i + (result->m * 1000000L);
}

/*
 * tusleep - sleep for given interval
 * usec - sleep time in microseconds
 */
void tusleep(unsigned long usec)
{
#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet = TSigBlock(SigSet);
#endif /* SIGBLOCK */
    usleep(usec);
#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
}

/*
 * tsleep - sleep for given interval
 * sec - sleep time in seconds
 */
void tsleep(unsigned long sec)
{
#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet = TSigBlock(SigSet);
#endif /* SIGBLOCK */
                sleep(sec);
#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
}


#endif /* TIERRA */

#if defined(TIERRA)||defined(ARGTIE)||\
    defined(GENALIGN)||defined(THREADTREE)||\
    defined(PROBE)||defined(SOUPUPDTRC)

int8_t *getdirnam(int8_t *filnam)
{   int8_t *dirnam=NULL;
    int32_t filnamlen=strlen((const char *)filnam),i;

    /* this malloc should be replaced with a signal protected
       allocation call using memory profiling if Tierra uses
       this function */
    if((dirnam=malloc(filnamlen+1)))
    {   if(filnamlen) 
        {   for(i=filnamlen-1;i>=0;i--)
                if(filnam[i]=='/')
                    break;
            if(i>0)
            {   strncpy((char *)dirnam,(const char *)filnam,i);
                dirnam[i]='\0';
            }
            else
            {   strncpy((char *)dirnam,(const char *)((i==0)?"/":""),1);
                dirnam[1]='\0';
            }
        }
        else
            dirnam[0]='\0';
    }
    else
        perror("getdirnam");
    return dirnam;
}

/*
 * txdr_head_t - encode/decode Tierra head_t structure
 *
 * xdrs - XDR handle
 * objp - pointer to head_t structure
 * Returns: return from xdr_head_t()
 *
 */
bool_t txdr_head_t(XDR *xdrs, head_t *objp)
{   bool_t rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */
    rtnval=xdr_head_t(xdrs, objp);
#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
    return rtnval;
}

/*
 * txdr_GBindx_t - encode/decode Tierra GBindx_t structure
 *
 * xdrs - XDR handle
 * objp - pointer to GBindx_t structure
 * Returns: return from xdr_GBindx_t()
 *
 */
bool_t txdr_GBindx_t(XDR *xdrs, GBindx_t *objp)
{   bool_t rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */
    rtnval=xdr_GBindx_t(xdrs, objp);
#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
    return rtnval;
}

/*
 * txdr_indx_t - encode/decode indx_t structure
 *
 * xdrs - XDR handle
 * objp - pointer to index_t structure
 * Returns: return from txdr_indx_t()
 *
 */
bool_t txdr_indx_t(XDR *xdrs, indx_t *objp)
{   bool_t rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */
    rtnval=xdr_indx_t(xdrs, objp);
#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
    return rtnval;
}

/*
 * txdr_FilThrdAnaDat - encode/decode Tierra FilThrdAnaDat structure
 *
 * xdrs - XDR handle
 * objp - pointer to FilThrdAnaDat structure
 * Returns: return from xdr_FilThrdAnaDat()
 *
 */
void txdr_FilThrdAnaDat(XDR *xdrs, FilThrdAnaDat *objp)
{
#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */
    if(!xdr_FilThrdAnaDat(xdrs, objp))
        porterrmsg(1207,"txdr_FilThrdAnaDat failed",1);
#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
}

/*
 * txdr_BaseCallLvlIntrv - encode/decode Tierra BaseCallLvlIntrv structure
 *
 * xdrs - XDR handle
 * objp - pointer to BaseCallLvlIntrv structure
 * Returns: return from xdr_BaseCallLvlIntrv()
 *
 */
void txdr_BaseCallLvlIntrv(XDR *xdrs, BaseCallLvlIntrv *objp)
{
#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */
    if(!xdr_BaseCallLvlIntrv(xdrs, objp))
        porterrmsg(1208,"txdr_BaseCallLvlIntrv failed",1);
#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
}

/*
 * txdr_IdxThreadDat - encode/decode Tierra IdxThreadDat structure
 *
 * xdrs - XDR handle
 * objp - pointer to IdxThreadDat structure
 * Returns: return from xdr_IdxThreadDat()
 *
 */
void txdr_IdxThreadDat(XDR *xdrs, IdxThreadDat *objp)
{
#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */
    if(!xdr_IdxThreadDat(xdrs, objp))
        porterrmsg(1209,"txdr_FilThrdAnaDat failed",1);
#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
}

/*
 * txdr_ThrdAnaEvent - encode/decode Tierra ThrdAnaEvent structure
 *
 * xdrs - XDR handle
 * objp - pointer to ThrdAnaEvent structure
 * Returns: return from xdr_ThrdAnaEvent()
 *
 */
void txdr_ThrdAnaEvent(XDR *xdrs, ThrdAnaEvent *objp)
{

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */
    if(!xdr_ThrdAnaEvent(xdrs, objp))
        porterrmsg(1210,"txdr_ThrdAnaEvent failed",1);
#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
}

/*
 * txdr_SoupUpdEvent - encode/decode Tierra SoupUpdEvent structure
 *
 * xdrs - XDR handle
 * objp - pointer to SoupUpdEvent structure
 * Returns: return from xdr_SoupUpdEvent()
 *
 */
void txdr_SoupUpdEvent(XDR *xdrs, SoupUpdEvent *objp)
{
#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */
    if(!xdr_SoupUpdEvent(xdrs, objp))
        porterrmsg(1211,"txdr_SoupUpdEvent failed",1);
#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
}

/*
 * txdr_FilGenThrdDat - encode/decode Tierra FilGenThrdDat structure
 *
 * xdrs - XDR handle
 * objp - pointer to FilGenThrdDat structure
 * Returns: return from xdr_FilGenThrdDat()
 *
 */
void txdr_FilGenThrdDat(XDR *xdrs, FilGenThrdDat *objp)
{
#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */
    if(!xdr_FilGenThrdDat(xdrs, objp))
        porterrmsg(1212,"txdr_FilGenThrdDat failed",1);
#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
}

/*
 * txdr_FilInstrThrd - encode/decode Tierra FilInstrThrd structure
 *
 * xdrs - XDR handle
 * objp - pointer to FilInstrThrd structure
 *
 */
void txdr_FilInstrThrd(XDR *xdrs, FilInstrThrd *objp)
{
#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */
    if(!xdr_FilInstrThrd(xdrs, objp))
        porterrmsg(1213,"txdr_FilInstrThrd failed",1);
#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
}

/*
 * txdr_GBGenome - encode/decode GBGenome structure
 *
 * xdrs - XDR handle
 * objp - pointer to GBGenome structure
 * Returns: return from txdr_GBGenome()
 *
 */
bool_t txdr_GBGenome(XDR *xdrs, GBGenome *objp)
{   bool_t rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */
    rtnval=xdr_GBGenome(xdrs, objp);
#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
    return rtnval;
}

/*
 * txdr_GBGenBits - encode/decode GBGenBits structure
 *
 * xdrs - XDR handle
 * objp - pointer to GBGenBits structure
 * Returns: return from txdr_GBGenBits()
 *
 */
bool_t txdr_GBGenBits(XDR *xdrs, GBGenBits *objp)
{   bool_t rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */
    rtnval=xdr_GBGenBits(xdrs, objp);
#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
    return rtnval;
}

#endif /* defined(TIERRA)||defined(ARGTIE)||
          defined(GENALIGN)||defined(THREADTREE)||
          defined(PROBE)||defined(SOUPUPDTRC) */

#if defined(TIERRA)||defined(ARGTIE)||\
    defined(GENALIGN)||defined(THREADTREE)||\
    defined(PROBE)||\
    defined(SOUPUPDTRC)
/*
 * ByteXdrWrdSize - convert length in bytes to length in xdrwrd structures
 *
 * bytelen - length in bytes
 */
int32_t ByteXdrWrdSize(int32_t bytelen)
{   return(((bytelen-1)/sizeof(xdrwrd))+1);
}
#endif /* defined(TIERRA)||defined(ARGTIE)||
          defined(GENALIGN)||defined(THREADTREE)||
          defined(PROBE)||
          defined(SOUPUPDTRC) */

#if defined(TIERRA)||defined(PROBE)

/*
 * Lbl2Int - convert genotype label to gene bank index
 *
 *  s - genotype label
 *
 * returns the gene bank index integer
 *
 */
int32_t Lbl2Int(int8_t *s)
{   int32_t index;
#ifdef BIGNAMES
int32_t i;
#endif /* BIGNAMES */
#ifdef BIGNAMES
    if (s[0]=='-')
        index=-1;
    else
        for(index=i=0;i<3;i++)
            index=(index*52)+((s[i]>='a')?(s[i]-'a'):(26+s[i]-'A'));
#else /* BIGNAMES */
    index=(s[0]=='-')?-1:((s[2]-'a')+(26*(s[1]-'a'))+(676*(s[0]-'a')));
#endif /* BIGNAMES */
    return index;
}

/*
 * Int2Lbl - convert gene bank index to genotype label
 *
 *  i - gene bank index
 *
 * returns the genotype label in a 4 character static array
 *
 */
int8_t *Int2Lbl(int32_t i)
{   static int8_t s[4];

#ifdef BIGNAMES
    int32_t index;

    if (i < 0)
    {   tstrcpy(s, "---", TARRAYSIZE(s));
        return s;
    }
    index = i / (52 * 52);
    if (index >= 26)
        s[0] = 'A' + index - 26;
    else
        s[0] = 'a' + index;
    i %= (52 * 52);
    index = i / 52;
    if (index >= 26)
        s[1] = 'A' + index - 26;
    else
        s[1] = 'a' + index;
    i %= 52;
    index = i;
    if (index >= 26)
        s[2] = 'A' + index - 26;
    else
        s[2] = 'a' + index;
    s[3] = 0;
#else /* BIGNAMES */
    if(i<0)
        tstrcpy((char *)s, (const char *)"---", TARRAYSIZE(s));
    else
    {   s[0]='a'+((int32_t)(i/676));
        i%=676;
        s[1]='a'+((int32_t)(i/26));
        i%=26;
        s[2]='a'+(int32_t)i;
        s[3]=0;
    }
#endif /* BIGNAMES */
    return s;
}
#endif /* defined(TIERRA)||defined(PROBE) */

#ifdef TIERRA

#ifdef SIGBLOCK
/*
 * SetSigSet - construct global composite signal mask from SIGIO and SIGINT
 *
 * Returns: none
 */
void SetSigSet(void)
{   sigemptyset(&SigSet);
    sigaddset(&SigSet,SIGIO);
    sigaddset(&SigSet,SIGINT);
}

/*
 * TSigBlock - add signals to current set of blocked signals
 *
 * value - signals to be added
 *
 * Returns: previous set of blocked signals
 *
 * The callers block SIGIO and SIGINT around heap, stdio, clock and file
 * calls so that a signal handler cannot run in the middle of one. Only
 * the audio server needs that: TieSigIO calls AcceptClient with
 * TIEAUDIO and does nothing without it, and T_sig_int only sets
 * TC_Menu. Without TIEAUDIO, TSigBlock and TSigRelease leave the mask
 * alone, which saves two system calls per call (Phase 3b): there was
 * about one call in every nine Tierra instructions, mostly from the tfree
 * after each movii.
 */
sigset_t TSigBlock(sigset_t value)
{   sigset_t oset;
#ifdef TIEAUDIO
    while(1)
        if(!sigprocmask(SIG_BLOCK, &value, &oset))
            break;
#else /* TIEAUDIO */
    (void)value;
    sigemptyset(&oset);
#endif /* TIEAUDIO */
    return oset;
}

/*
 * TSigRelease - remove signals from current set of blocked signals
 *
 * value - signals to be removed
 *
 * Returns: none
 */
void TSigRelease(sigset_t value)
{
#ifdef TIEAUDIO
    while(1)
        if(!sigprocmask(SIG_SETMASK, &value, NULL))
            break;
#else /* TIEAUDIO: TSigBlock blocked nothing */
    (void)value;
#endif /* TIEAUDIO */
}

/*
 * TSigQuery - query current set of blocked signals
 *
 * Returns: previous set of blocked signals
 */
sigset_t TSigQuery(void)
{   sigset_t oset,value;
    memset(&value,0,sizeof(value));
    while(1)
        if(!sigprocmask(SIG_BLOCK, &value, &oset))
            break;
    return oset;
}

void SetAsyncSkt(int sock)
{   int32_t sktflg;
    errno=0;
    if((sktflg=tfcntl(sock, F_GETFL, 0))>=0)
        if(tfcntl(sock, F_SETFL,sktflg|FASYNC)>=0)
            tfcntl(sock, F_SETOWN, getpid());
    if(errno)
        porterrmsg(1215,NULL,1);
}

/*
 * TieSignal - associate handler with given signal
 *
 * sigval - signal number
 * sighndl - pointer to signal handler
 *
 * Returns:
 */
void TieSignal(int32_t sigval, void (*sighndl)(int))
{
    struct sigaction act;

    memset(&act, 0, sizeof(struct sigaction));
    act.sa_handler=sighndl;
    sigaction(sigval, &act, NULL);
}
#ifdef QRYSIGNALHNDLR
__sighandler_t QrySignalHndlr(sigval)
int32_t sigval;
{   struct sigaction oldact;
    sigaction(sigval,NULL,&oldact);
    return oldact.sa_handler;
}
#endif /* QRYSIGNALHNDLR */
#endif /* SIGBLOCK */
#endif /* TIERRA */

#ifdef TIERRA

#ifdef TIEAUDIO

/*
 * tgetprotobyname - get protoent structure by protocol name
 *
 * name - pointer to protocol name
 * Returns: return from getprotobyname()
 *             (pointer to protoent structure)
 */
struct protoent *tgetprotobyname(int8_t *name)
{   struct protoent *rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    rtnval=getprotobyname((const char *)name);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

   return rtnval;
}

/*
 * tsocket - create socket
 *
 * domain - normally AF_INET, see socket(2)
 * type - socket type (ex SOCK_STREAM, SOCK_DGRAM)
 * protocol - socket protocol
 *
 * Returns: return from socket()
 *
 */
int32_t tsocket(int32_t domain, int32_t type, int32_t protocol)
{   int32_t rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    rtnval=socket(domain, type, protocol);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

   return rtnval;
}

/*
 * tbind - link socket to ip address
 * 
 * s - socket descriptor
 * name - structure containing address to be linked to socket
 * namelen - size of address structure
 *
 * Returns: return from bind()
 *
 */
int32_t tbind(int32_t s, struct sockaddr *name, int32_t namelen)
{   int32_t rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    rtnval=bind(s, name, namelen);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

   return rtnval;
}

/*
 * tlisten - link socket to ip address
 * 
 * s - socket descriptor
 * bklog - size of listen backlog
 *
 * Returns: return from listen()
 *
 */
int32_t tlisten(int32_t s, int32_t bklog)
{   int32_t rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    rtnval=listen(s,bklog);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

   return rtnval;
}

/*
 * taccept - accept incoming connection
 * s - socket descriptor
 * addr - source of incoming connection
 * addrlen - length of addr buffer
 * Returns: return from accept()
 */
int32_t taccept(int32_t s, struct sockaddr *addr, socklen_t *addrlen)
{   int32_t rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    rtnval=accept(s, addr, addrlen);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

    return rtnval;
}

/*
 * tclosesocket - close socket
 *
 * fd - socket descriptor
 * Returns: return from close() or closesocket() (Win32)
 */
int32_t tclosesocket(int32_t fd)
{   int32_t rtnval;


      rtnval=tclose(fd);

   return rtnval;
}

/*
 * tsend - send message using given socket
 * s - socket descriptor
 * msg - pointer to message buffer
 * len - size of message buffer
 * flags - see send(2)
 * Returns: return from send()
 */
int32_t tsend(int32_t s, int8_t *msg, int32_t len, int32_t flags)
{   int32_t rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */


#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    for(;;)
    {   if((rtnval=send(s, msg, len, flags))<0)
        {
            if(!((errno==ECONNREFUSED)||(errno==ENOBUFS)))
               break;
        }
        else
           break;
    }

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
    return rtnval;
}

/*
 * tselect - select socket for I/O ready
 *
 * width - number of bits in select mask (1/socket to be checked)
 * readfds - fd_set select mask for "read" sockets
 * writefds - fd_set select mask for "read" sockets
 * exceptfds - fd_set select mask for "read" sockets
 * tmeout - timeval structure holding maximum wait for ready socket
 *
 * Returns: return from select()
 */
int32_t tselect(int32_t width, fd_set *readfds, fd_set *writefds, fd_set *exceptfds,
    struct timeval *tmeout)
{   int32_t rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    rtnval=select(width, readfds, writefds, exceptfds, tmeout);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

    return rtnval;
}

/*
 * tsetsockopt - setsockopt socket for I/O ready
 *
 */
int32_t tsetsockopt(int s, int level, int optname, void *optval, socklen_t optlen)
{   int32_t rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    rtnval=setsockopt(s,level,optname,optval,optlen);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

    return rtnval;
}
/*
 * tgethostbyname - get ip address using host name
 *
 * name - pointer to host name string
 *
 * Returns: return from gethostbyname()
 *
 */
struct hostent *tgethostbyname(int8_t *name)
{   struct hostent *rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    rtnval=gethostbyname((const char *)name);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

   return rtnval;
}

/*
 * tgethostname - get name of local host
 *
 * name - buffer to hold host name
 * namelen - size of host name buffer
 *
 * Returns:  0 - successful
 *          -1 - failure
 *
 */
int32_t tgethostname(int8_t *name, int32_t namelen)
{   int32_t rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

    char *hostnamenv;

#ifdef POSIX
    struct utsname buf;
#endif /* POSIX */

   rtnval=0;

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

#ifdef POSIX
    if(uname(&buf))  
        rtnval=-1;
    else
        strncpy(name, buf.nodename, namelen);
#else /* POSIX */

    if((hostnamenv=getenv("HOSTNAME")))    /* bounded (Phase 3) */
        snprintf((char *)name, (size_t)namelen, "%s", hostnamenv);
    else
        rtnval=-1;
#endif /* POSIX */

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

   return rtnval;
}
#endif /* TIEAUDIO */





int32_t tgettimeofday(struct timeval *tp, struct timezone *tzp)
{   int32_t rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    rtnval=gettimeofday(tp, tzp);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

    return rtnval;
}

/*
 * tfcntl - manipulate file descriptor
 *
 * fd - file descriptor
 * cmd - command according to fcntl(2)
 * arg - command data if any according to fcntl(2)
 *
 */
int32_t tfcntl(int32_t fd, int32_t cmd, int32_t arg)
{   int32_t rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    rtnval=fcntl(fd, cmd, arg);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

   return rtnval;
}
#endif /* TIERRA */

#if defined(TIERRA)||defined(ARGTIE)||\
    defined(GENALIGN)||defined(THREADTREE)||\
    defined(PROBE)||\
    defined(SOUPUPDTRC)

/*
 * tsnprintf - sprintf into a buffer of the given size, with the signals
 *             blocked (Phase 3, step 7; it replaces tsprintf)
 *
 * Writes at most size - 1 characters and a NUL, like vsnprintf. Returns
 * the length of the text in buf, as tsprintf did. A text that does not
 * fit is cut off; V6.02 wrote past the end of the buffer.
 */
int32_t tsnprintf(void *buf, size_t size, const char *fmt, ...)
{   va_list args;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet = TSigBlock(SigSet);
#endif /* SIGBLOCK */

    va_start(args, fmt);
    vsnprintf((char *)buf, size, fmt, args);
    va_end(args);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

    return (int32_t)strlen((const char *)buf);
}

/*
 * tstrcpy - strcpy into a buffer of the given size (Phase 3, step 7)
 *
 * Copies at most size - 1 characters and a NUL. Returns dst.
 */
char *tstrcpy(void *dst, const void *src, size_t size)
{   if (size)
        snprintf((char *)dst, size, "%s", (const char *)src);
    return (char *)dst;
}

/*
 * tcalloc - calloc for arrays not greater than 64K
 *
 * num  - number of elements to be allocated
 * siz  - single element size in bytes
 * label - MemProf label
 *
 * Returns:
 * tp - pointer to new buffer.
 */
int8_t Fp tcalloc(uint32_t num, uint32_t siz, int32_t label)
{   int8_t Fp tp;
#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet = TSigBlock(SigSet);
#endif /* SIGBLOCK */

    tp = (int8_t Fp) calloc(num, siz);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

    if (!tp)
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
    "tcalloc() error: calloc failed, num: %d siz: %d label: %d ",
            num, siz, label);
        porterrmsg(1201,(char *)(&(Fbuf[0])),1);
    }

#ifdef MEM_PROF
    MemStats(label, 1, num * siz);
#endif /* MEM_PROF */
    return tp;
}

/*
 * tfgets - get line from file
 * 
 * s - pointer to line buffer
 * n - size of line buffer 
 * filehndl - pointer to FILE structure forfile being read from
 *
 * Returns: pointer to line buffer
 *
 */
int8_t *tfgets(int8_t *s, int32_t n, FILE *filhndl)
{   int8_t *rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    rtnval=(int8_t *)fgets((char *)s, n, filhndl);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

   return rtnval;
}

/*
 * tfclose - close file
 *
 * filhndl - pointer to FILE structure
 *
 */
int32_t tfclose(FILE *filhndl)
{   int32_t rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    rtnval=fclose(filhndl);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

   return rtnval;
}

/*
 * tfree - free block of 64k or less
 *
 * ptr - block pointer
 * siz - block size
 * label - block MEM_PROF label
 *
 * Returns: none
 */
/* free for arrays not greater than 64K */
void tfree(void *ptr, int32_t siz, int32_t label)
{
#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet = TSigBlock(SigSet);
#endif /* SIGBLOCK */

    free(ptr);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

#ifdef MEM_PROF
    MemStats(label, 0, siz);
#endif /* MEM_PROF */
}

/*
 * thcalloc - calloc for arrays of greater than 64K
 *
 * num  - number of elements to be allocated
 * siz  - single element size in bytes
 * label - MemProf label
 *
 * Returns:
 * hp - pointer to new buffer.
 */
int8_t Hp thcalloc(uint32_t num, uint32_t siz, int32_t label)
{   int8_t Hp hp;
#ifdef SIGBLOCK
     sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet = TSigBlock(SigSet);
#endif /* SIGBLOCK */

    hp = (int8_t *) calloc(num, siz);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

    if (!hp)
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
    "thcalloc() error: calloc failed, num: %d siz: %d label: %d ",
            num, siz, label);
        porterrmsg(1202,(char *)(&(Fbuf[0])),1);
    }

#ifdef MEM_PROF
    MemStats(label, 1, num*siz);
#endif /* MEM_PROF */
    return hp;
}

/*
 * tfread - read array of elements from file
 *
 * ptr - array buffer to hold elements read
 * size - single element size
 * n - number of elements to read
 * stream - pointer to FILE structure
 *
 * Returns:
 * r_size - bytes read
 */
int32_t tfread(int8_t *ptr, int32_t size, int32_t n, FILE *stream)
{   int32_t r_size = 0;
#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */


#ifdef SIGBLOCK
    SigSaveSet = TSigBlock(SigSet);
#endif /* SIGBLOCK */

    r_size = fread(ptr, size, n, stream);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

    if (r_size != n)
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "Tierra tfread() inconsistency: n = %d  r_size = %d",
            n, r_size);
        porterrmsg(1203,(char *)(&(Fbuf[0])),1);
    }
    return r_size;
}

/*
 * tfwrite - write array of elements to file
 *
 * ptr - array to be written
 * size - single element size
 * n - number of elements to write
 * stream - pointer to FILE structure
 *
 * Returns:
 * r_size - bytes written
 */
int32_t tfwrite(int8_t *ptr, int32_t size, int32_t n, FILE *stream)
{   int32_t r_size = 0;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet = TSigBlock(SigSet);
#endif /* SIGBLOCK */

    r_size = fwrite(ptr, size, n, stream);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

    if (r_size != n)
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "Tierra tfwrite() inconsistency: n = %d  r_size = %d",
            n, r_size);
        porterrmsg(1204,(char *)(&(Fbuf[0])),1);
    }
    return r_size;
}

/*
 * tseek - set current file position as specified
 *
 * fp - pointer to FILE structure
 * rpos - specified file position
 * mode - not used
 *
 * Returns: error - return from fseek()
 */
int32_t tseek(FILE * fp, long rpos, int mode)
{   int error;
#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet = TSigBlock(SigSet);
#endif /* SIGBLOCK */

    error = fseek(fp, rpos, SEEK_SET);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
    return (error);
}

/*
 * tfprintf - formatted print to file
 *
 * filhndl - pointer to FILE structure
 * fmt - format string
 *
 * Returns: return from vfprintf()
 *
 */
#ifdef HAVE_STDARG_H
int32_t tfprintf(FILE *filhndl, const char *fmt, ...)
#else /* HAVE_STDARG_H */
int32_t tfprintf(va_alist)
va_dcl
#endif /* HAVE_STDARG_H */
{   va_list args;
    int32_t rtnval;

#ifndef HAVE_STDARG_H
FILE *filhndl;
int8_t *fmt;
#endif /* HAVE_STDARG_H */

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet = TSigBlock(SigSet);
#endif /* SIGBLOCK */

#ifdef HAVE_STDARG_H
    va_start(args, fmt);
#else /* HAVE_STDARG_H */
    va_start(args);
#endif /* HAVE_STDARG_H */

#ifndef HAVE_STDARG_H
    filhndl=va_arg(args, FILE *);
    fmt=va_arg(args, char *);
#endif /* HAVE_STDARG_H */

    rtnval=vfprintf(filhndl, (const char *)fmt, args);
    va_end(args);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

    return rtnval;
}

/*
 * tietime - get current time in seconds
 *
 * tloc - pointer to time_t structure to hold time
 *
 * Returns: current time in time_t structure
 *
 */
time_t tietime(time_t *tloc)
{   time_t rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    rtnval=time(tloc);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

   return rtnval;
}

/*
 * tgets - get line from stdin
 *
 * s - buffer to hold input line
 * size - size of input line buffer
 *
 */
int8_t *tgets(int8_t *s, int32_t size)
{   int8_t *rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    rtnval=(int8_t *)fgets((char *)s, size, stdin);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

   return rtnval;
}

/*
 * tfflush - flush file stream
 *
 * filhndl - pointer to FILE structure for stream to be flushed
 *
 * Returns: return from fflush()
 *
 */
int32_t tfflush(FILE *filhndl)
{   int32_t rtnval=0;
#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    rtnval=fflush(filhndl);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
   return rtnval;
}

/*
 * txdrmem_create - link encode/decode buffer and XDR encode or decode
 *                     operation to XDR handle
 * xdrs - XDR handle
 * addr - pointer to encode/decode buffer
 * size - size of encode/decode buffer
 * op - XDR_ENCODE or XDR_DECODE
 */
void txdrmem_create(XDR *xdrs, int8_t *addr, uint32_t size, enum xdr_op op)
{

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    xdrmem_create(xdrs, (caddr_t)addr, (u_int)size, op);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
}

/*
 * txdr_destroy - disassociate encode/decode buffer and
 *                XDR encode/decode operation from XDR handle
 *
 * xdrs - XDR handle
 * addr - pointer to encode/decode buffer
 * size - size of encode/decode buffer
 * op - XDR_ENCODE or XDR_DECODE
 */
void txdr_destroy(XDR *xdrs)
{   

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    xdr_destroy(xdrs);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
}

/*
 * txdr_getpos - get current position in encode/decode buffer
 *               for given XDR handle
 *
 * xdrs - XDR handle
 * Returns: return from xdr_getpos()
 */
uint32_t txdr_getpos(XDR *xdrs)
{   uint32_t rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    rtnval=xdr_getpos(xdrs);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
    return rtnval;
}

/*
 * twrite - write to file descriptor
 *
 * fd - file descriptor
 * buf - pointer to buffer to be written
 * nbyte - number of bytes to be written
 *
 */
int32_t twrite(int32_t fd, char *buf, int32_t nbyte)
{   int32_t rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    rtnval=write(fd, buf, nbyte);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

   return rtnval;
}

/*
 * tclose - close file descriptor
 *
 * fd - file descriptor
 *
 */
int32_t tclose(int32_t fd)
{   int32_t rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    rtnval=close(fd);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

   return rtnval;
}

/*
 * tftell - get current position in file for given stream
 * stream - pointer to FILE structure for given file stream
 * Returns: return from ftell()
 */
int32_t tftell(FILE *stream)
{   int32_t rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    rtnval=ftell(stream);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
    return rtnval;
}

/*
 * tstat - get file status
 *
 * path - path name of given file
 * buf - pointer to stat structure to contain returned status
 * Returns: return from stat() - 0=success, -1=error
 */
int32_t tstat(char *path, struct stat *buf)
{   int32_t rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    rtnval=stat((const char *)path, buf);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
    return rtnval;
}

/*
 * tread - read from file descriptor
 *
 * fd - file descriptor
 * buf - pointer to buffer to hold data read
 * nbyte - number of bytes to be read
 * Return: return from read() - number of bytes read
 */
int32_t tread(int32_t fd, int8_t *buf, int32_t nbyte)
{   int32_t rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    rtnval=read(fd, buf, nbyte);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
    return rtnval;
}

/*
 * tunlink - delete given file
 * path - pathname of given file
 * Returns: return from unlink - 0=success, -1=error
 */
int32_t tunlink(int8_t *path)
{   int32_t rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    rtnval=unlink((const char *)path);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
    return rtnval;
}

/*
 * tisatty - test for interactive terminal linked to file descriptor
 * fd - given file descriptor
 * Returns: from isatty() - 1=linked to interactive terminal, 0=not linked
 */
int tisatty(int fd)
{   int rtnval;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    rtnval=isatty(fd);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

    return rtnval;
}

/*
 * trecalloc - recalloc for Unix, or for DOS arrays not greater than 64K
 *
 * ptr   - pointer to buffer to be reallocated
 * nsiz  - new buffer size
 * osiz  - old buffer size
 * label - MemProf label
 *
 * Returns:
 * tp - pointer to new buffer.
 *
 */
void *trecalloc(
    void *ptr,
    uint32_t nsiz, /* new array size */
    uint32_t osiz, /* old array size */
    int32_t label)
{   int8_t Fp tp;
    uint32_t swapsiz = (osiz < nsiz) ? osiz : nsiz;

    tp=tcalloc(nsiz, 1, label);
    if (ptr)
    {   memcpy(tp, ptr, swapsiz);
        tfree(ptr, osiz, label);
        ptr = NULL;
    }
    return (void *) tp;
}

void porterrmsg(int32_t errlbl, char *errmsg, int32_t fatal)
{	int sverrno;
#if !defined(ARGTIE)&&!defined(PROBE)&&!defined(THREADTREE)&&\
    !defined(GENALIGN)&&!defined(SOUPUPDTRC)
    char syserrtxt[256];
#endif /* !defined(ARGTIE)&&!defined(PROBE)&&!defined(THREADTREE)&&
       !defined(GENALIGN)&&!defined(SOUPUPDTRC) */

    sverrno=errno;
#if defined(ARGTIE)||defined(PROBE)||defined(THREADTREE)||\
    defined(GENALIGN)||defined(SOUPUPDTRC)
    tfprintf(stderr,"%s\n", (errmsg)?errmsg:(strerror(sverrno)));
    /* V6.02 exited with errno, which is 0 after most errors, so a fatal
     * error looked like success (fixed in Phase 3, step 6). */
    if(fatal)
        exit(sverrno ? sverrno : 1);
#else /* defined(ARGTIE)||defined(PROBE)||
         defined(THREADTREE)||defined(GENALIGN)||defined(SOUPUPDTRC) */
    /* V6.02 copied only strerror() here and left syserrtxt uninitialized
     * when a message was given, so FEError printed stack contents
     * (Phase 0, si1 without SHADOW; fixed in Phase 3, step 6). */
    snprintf(&(syserrtxt[0]), sizeof(syserrtxt), "%s",
        (errmsg)?errmsg:(strerror(sverrno)));
    FEError(-1*errlbl, (fatal)?EXIT:NOEXIT,NOWRITE,&(syserrtxt[0]));
#endif /* defined(ARGTIE)||defined(PROBE)||
          defined(THREADTREE)||defined(GENALIGN)||defined(SOUPUPDTRC) */
}

/*
 * InitDynArr - initialize empty dynamic array
 *
 * dynarr - pointer to dynamic array structure
 * elsize - dynamic array element size
 */
void InitDynArr(DynArr *dynarr, int32_t elsize, int32_t indir)
{   memset(dynarr, 0, sizeof(DynArr));
    dynarr->dyna_ctrl.dync_elsize=elsize;
    dynarr->dyna_ctrl.dync_indir=indir;
}

/*
 * AddDynArrEl - add entry to dynamic array
 *
 * dynarr - pointer to dynamic array structure
 * newelem - element of dynamic array to allocate
 *           -1 = next available
 * allocincr - amount by which to increase array size
 * memprof1 - memory profile label for main(direct)/pointer(indirect) array
 * memprof2 - memory profile label for structure of indirect array
 */
int32_t AddDynArrEl(DynArr *dynarr, int32_t newelem, int32_t allocincr, int32_t memprof1,
    int32_t memprof2)
{   int32_t oldsize, rtnnewelem, alocelmsize;

    rtnnewelem=(newelem<0)?(dynarr->dyna_ctrl.dync_elmused):newelem;
    alocelmsize=(dynarr->dyna_ctrl.dync_indir)?
        sizeof(void *):(dynarr->dyna_ctrl.dync_elsize);
    if((dynarr->dyna_ctrl.dync_elmaloc)<=rtnnewelem)
    {   oldsize=dynarr->dyna_ctrl.dync_elmaloc;
        (dynarr->dyna_ctrl.dync_elmaloc)=rtnnewelem+allocincr;
        (dynarr->dyna_array)=
            (void *)threcalloc(dynarr->dyna_array,
            (dynarr->dyna_ctrl.dync_elmaloc)*alocelmsize,
            oldsize*alocelmsize, memprof1);
    }
    if(dynarr->dyna_ctrl.dync_indir)
    {   if(!(((void **)(dynarr->dyna_array))[rtnnewelem]))
        {   (((void **)(dynarr->dyna_array))[rtnnewelem])=
                (void *)tcalloc(1, dynarr->dyna_ctrl.
                dync_elsize, memprof2);
            (dynarr->dyna_ctrl.dync_elmused)++;
        }
        else
            rtnnewelem=(-1);
    }
    return rtnnewelem;
}

/*
 * FreeDynArr - free dynamic array
 * dynarr - pointer to dynamic array
 * memprof - MemProf label
 */
void FreeDynArr(DynArr *dynarr, int32_t memprof1, int32_t memprof2)
{   int32_t i;
    if(dynarr->dyna_array)
    {   if(dynarr->dyna_ctrl.dync_indir)
        {   for(i=0;i<(dynarr->dyna_ctrl.dync_elmaloc);i++)
                if(((void **)(dynarr->dyna_array))[i])
                    thfree(((void **)(dynarr->dyna_array))[i],
                        dynarr->dyna_ctrl.dync_elsize, memprof2);
            thfree(dynarr->dyna_array,
                (dynarr->dyna_ctrl.dync_elmaloc)*sizeof(void *), memprof1);
        }
        else
            thfree(dynarr->dyna_array,
                (dynarr->dyna_ctrl.dync_elmaloc)*
                (dynarr->dyna_ctrl.dync_elsize), memprof1);
    }
    InitDynArr(dynarr, dynarr->dyna_ctrl.dync_elsize,
        dynarr->dyna_ctrl.dync_indir);
}

/*
 * tfopen - open file
 *
 * name - name of file to open
 * type - "open" mode supplied to fopen()
 *
 * Returns:
 * filhndl - pointer to FILE structure for opened file
 */
FILE *tfopen(int8_t *filename, int8_t *type)
{   FILE *filhndl;

#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */

    filhndl=fopen((const char *)filename, (const char *)type);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

   return filhndl;
}

/*
 * txdr_I32s - encode/decode Tierra int32_t structure
 *
 * xdrs - XDR handle
 * objp - pointer to int32_t structure
 *
 */
void txdr_I32s(XDR *xdrs, int32_t *objp)
{
#ifdef SIGBLOCK
    sigset_t SigSaveSet;
#endif /* SIGBLOCK */

#ifdef SIGBLOCK
    SigSaveSet=TSigBlock(SigSet);
#endif /* SIGBLOCK */
    if(!xdr_I32s(xdrs, objp))
        porterrmsg(1214,"txdr_I32s failed",1);
#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */
}

/*
 * thfree - free for arrays of greater than 64K
 *
 * ptr - block pointer
 * siz - block size
 * label - block MEM_PROF label
 *
 * Returns: none
 */
void thfree(void *ptr, int32_t siz, int32_t label)
{
#ifdef SIGBLOCK
    sigset_t SigSaveSet;

    SigSaveSet = TSigBlock(SigSet);
#endif /* SIGBLOCK */

    free(ptr);

#ifdef SIGBLOCK
    TSigRelease(SigSaveSet);
#endif /* SIGBLOCK */

#ifdef MEM_PROF
    MemStats(label, 0, siz);
#endif /* MEM_PROF */
}

/*
 * threcalloc - huge recalloc for arrays of greater than 64K
 * 
 * ptr   - pointer to buffer to be reallocated
 * nsiz  - new buffer size
 * osiz  - old buffer size
 * label - MemProf label
 *
 * Returns:
 * hp - pointer to new buffer.
 */
void *threcalloc(
    void *ptr,
    uint32_t nsiz, /* new array size */
    uint32_t osiz, /* old array size */
    int32_t label)
{
    int8_t Hp hp;

    if((hp=realloc(ptr, nsiz)))
    {   if(nsiz>osiz)
            memset(&(hp[osiz]), 0, nsiz-osiz);
    }
    else
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
    "threcalloc() error: realloc failed, num: %d siz: %d label: %d ",
            nsiz, 1, label);
        porterrmsg(1202,(char *)(&(Fbuf[0])),1);
    }
    return (void *) hp;
}

#endif /* defined(TIERRA)||defined(ARGTIE)||
          defined(GENALIGN)||defined(THREADTREE)||
          defined(PROBE)||
          defined(SOUPUPDTRC) */
