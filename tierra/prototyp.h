/* @(#)prototyp.h 1.3 11/18/94 */
/* prototyp.h 30-3-98 */
/* function prototypes for Tierra Simulator, included at end of tierra.h */
/* Tierra Simulator V5.0: Copyright (c) 1991 - 1998 */
/* Tom Ray & Virtual Life */

/*
 * h_sccsid: @(#)prototyp.h 1.4 4/26/92
 */

#ifndef PROTOTYP_H
#define PROTOTYP_H

#include "license.h"


extern int main (int argc, char *argv[]);


#ifdef TIERRA

extern void GoBrkClr (void);
extern void SavBrkDat (void);
extern void GetSoup (int argc, char *argv[]);
extern void life (void);
extern void WriteSoup (I32s close_disk);

extern void FEExit (I32s n);
extern void (*slicer) (void);  /* pointer to slicer function */
extern void ReapCheck (void);
extern void TimeSlice (I32s size_slice);
extern I32s FetchDecode (void);
void extcallvlintrvl (Pcells cp, Cpu *cpu);
extern I32s ThrdAnaCollTst (void);
extern void AllocThrdAnaCod (MemThrdAnaDat *thrdanadatbuf, I32s addr);
void entcallvlintrvl (void);
void CallLvlIntrvlDevChk (void);
extern void GenExTemp (I32s adrt, I32s tsize,
    I32s tmpcall, I32s tmpcmplflg);
extern void AllocThrdAnaEvent (MemThrdAnaDat *thrdanadatbuf);
extern void GenExExe (I32s adrt);
extern void ThrdAnaDatColl (I32s deathflag, I32s migrflag, I32s addr);
extern void IncrementIp (void);
extern void SystemWork (void);

extern I32u WhoIs (Pcells Fp cp, I32s target, I32s *hoffset);
extern void IncrNPrIp (void);
extern void UpRprIf (Pcells cp);
extern void mutate (void);
extern void extract (I32s si, I32s virtextr, I32s gi, I32s tadatrdy);
extern void FreeDynMem (void);
extern void ReadDynMem (void);
extern void ReadGeneBank (void);
extern void stats (void);
extern void plan (void);
extern I32s reaper (I32s ex, I32s sad, I32s extrmcod);
extern void InitDeadMem (I32s start, I32s size, I32s type);
extern void ReapCell (Pcells cr, I32s extrmcod);
extern void MutBookeep (I32s i,I32s instrflg,
    Pcells **clist,I32s *nclist);
extern void CellMutBookeep (Pcells *clist,I32s nclist);
void extcelcallvlintrvl (Pcells cp);
extern I32s ThrdAnaCollDone (Pcells tc, I32s deathflag, I32s migrflag);
extern void ThrdAnaDatSave (Pcells tc);
extern void MemDealloc (I32s x, I32s y);
extern void IncrSliceQueue (void);
extern void DecrSliceQueue (void);
extern void EntBotSlicer (Pcells nc);
extern void UpReaper (Pcells cp);
extern void DownReaper (Pcells cp);
extern void DownReperIf (Pcells cp);
extern void EntBotReaper (Pcells cp);
extern void RmvFrmReaper (Pcells cp);
extern void RmvFrmSlicer (Pcells rc);
extern void InitCell (I32s ar, I32s ci, Pcells cp);
extern void InitCpu (Cpu *cpu);
extern void ReapBookeep (Pcells cr);
extern void GoInject (void);
extern void GoHistoCtrl (void);
extern void PageHist (void);
extern void GoReprodEff (void);
extern void GoSizRprdEff (void);
extern void GoRprdEffDaught (int *abortflag);
extern void GoGenRprdEff (void);
extern void SizeSortOrder (int *abortflag, int mode);
extern void GenSortOrder (int *abortflag, int mode);
extern void TmplAdd (I32s si, TmpList * tl);
extern void TmplRem (I32s si, TmpList * tl);

extern void ChangeGeneBnker (I32s gb);
extern void GeneBnkerOn (void);
extern void RestoreGeneBnker (void);
extern void StartGeneBanker (void);
extern void StopGeneBanker (void);
extern void OpenGeneBanker (void);
extern void CloseGeneBanker (void);
extern void clrf (void);
extern void toger (void);
extern void togbf (void);
extern void togdf (void);
extern void togdr (void);
extern void togsr (void);
extern GList *GetAGen (I8s * crit);
extern GList *GetAGenExt (I8s * crit, I8s * ext);
extern I8s IsFree (I32s x);
extern I32s MemAlloc (I32s size, I32s pref, I32s tol);
extern void MemInit (void);
extern Pcells Inject (FpInst g, I32s size, Mem mg,
        I32s sad, I32s tol, I32s disk, float *rrpi,
        I32s immigrant, N32u immsrcnode);
extern I32s InjectFromBank
    (I8s * crit, I32s sad, I32s tol, I32s injectnum);
extern Pcells GetFreeCell (void);
extern void GBGarbageCollect (void);
extern void CellsGarbageCollect (void);
extern void VerifyGB (I32s zeropopchk, I32s cellgbgenchk);
extern void VerifyGQ (Pgl g);
extern void SavGeneBank (void);
extern void SavDynMem (void);
extern void DivideBookeep (Pcells mc, Pcells ne, I32s eject);
extern void DivGenBook (Pcells cp, Event InstExe,
        I32s reaped, I32s mom, I32s same, I32s disk, I32s mutflag);
extern void OutDisk (I32s bd, I32s size, I8s label[4]);
extern void ReapGenBook (Pcells cp, I32s mutflag);
extern void CalcAverages (void);
extern void CalcSoupMaxes (void);
extern void CalcSoupStats (void);
extern void CalcGBMaxes (SList Fp Fp lsl, I32s lsiz_sl);
extern void CalcGBStats (SList Fp Fp lsl, I32s lsiz_sl);
extern void CalcTimeSoup (void);
extern SList Fp Fp MkGBFromSoup (I32s * lsiz_sl, SList Fp Fp Fp lsl,
        I32s flag);
extern void FreeGB (SList Fp Fp Fp lsl, I32s * lsiz_sl);
extern void GetGenList (I32s flags);
extern void InitGList (Pgl g, I32s si, I32s gi, I32s size);
extern void CheckGenotype (Dem * cd, I32s flags, I32s * lsiz_sl,
        SList Fp Fp Fp lsl);
extern int gc (void);
extern I8s IsNewSize (I32s si, I32s lsiz_sl, SList Fp Fp lsl);
extern void NewSize (Dem * cd, I32s flags, I32s * lsiz_sl,
        SList Fp Fp Fp lsl);
extern I32s IsInGenQueue (
    Dem * cd, I32s hash, SList Fp Fp lsl, I32s flags);
extern I32s IsInGenBank (Dem * cd, I32s hash, I32s flags,
        SList Fp Fp lsl);
extern void ChangeTrack (I8s *track);
extern I32s NewGenotype (Dem * cd, I32s hash, SList Fp Fp lsl, I32s flags);
extern I8s IsSameGen (I32s size, FpInst g1, FpInst g2);
extern void AdjCtrlVars (void);
extern void CalcFlawRates (void);
extern void gq_add (GList * p);
extern void gq_movtop (GList * p);
extern I8s gq_swap (void);
extern void gq_rem (GList * p);
extern GList *gq_read (int si, int gi);
extern void printq (void);
extern void IncrLbl (I8s * lbln, I8s * lblo);
extern void MaxLbl (I8s * lbl, I8s * s);
extern void DelGenFile (Pgl tgl);
extern I8s WritGenFile (Pgl g, I8s file[]);
extern I32s GetGenFormat (Pgl g, I8s file[]);
extern void Ascii2Ebcdic (I8s * s);
extern void Ebcdic2Ascii (I8s * s);
extern void SetBit (I32u * seed, I32u bit, I32u value);
extern void DoRPNd (void);
extern void DoRPNu (void);
extern void DoFlags (void);
extern void DoMods (void);
extern void DoMods2 (void);
extern void DoMods3 (void);
extern void nop (void);
extern void not0 (void);
extern void notl (void);
extern void not (void);
extern void xor (void);
extern void ior (void);
extern void clrrf (void);
extern void clrfi (void);
extern void and (void);
extern void skip (void);
extern void add (void);
extern void mul (void);
extern void idiv (void);
extern void push (void);
extern void pop (void);
extern void stup (void);
extern void stdn (void);
extern void tcall (void);
extern void call (void);
extern void mov (void);
extern void movdd (void);
extern void movdi (void);
extern void movid (void);
extern void movii (void);
extern void adr (void);
extern I32s mal (I32s *sug_addr, I32s sug_size, I32s mode);
extern void malchm (void);
extern void divide (void);
extern void CheckCells (void);
extern I32s flaw (void);
extern I32s ctemplate (I32s * f, I32s * b, I32s * slim, I8s * mode,
        I32s tz, I32s dir, I32s tmpcall);
extern I8s IsPriv (Pcells cp, I32s a);
extern I8s IsBitPriv (Pcells cp, I32s a, I32s mode);
#ifdef EXECPROT
extern I8s PrivExec (Pcells cp, I32s a);
#endif /* EXECPROT */
#ifdef WRITEPROT
extern I8s PrivWrite (Pcells cp, I32s a);
#endif /* WRITEPROT */
#ifdef READPROT
extern I8s PrivRead (Pcells cp, I32s a);
extern I8s PrivReadRange (Pcells cp, I32s from, I32s to);
#endif /* READPROT */
extern I8s IsInsideCell (Pcells cp, I32s a);
extern void WhichCell (I32s a, Pcells Fp wce, I8s * md);
extern void SlicerPhoton (void);
extern I32s PhotonFit (I32s a, Instruction * PhotonInst, I32s PhotonSize);
extern I32s PhotonSlide (I32s a, Instruction * PhotonInst, I32s PhotonSize,
        I32s PhotonWidth);
extern void PhotonTranslate (Instruction * PhotonInst, I8s * PhotonWord);
extern void SlicerQueue (void);
extern void RanSlicerQueue (void);
extern void mut_site (HpInst s, I32s track);
extern void StupGenLists (void);
extern void GetNewSoup (void);
extern void GetOldSoup (FILE * inf);
extern void GenExMov (I32s to, I32s from,
    I32s srccpysegofst, I32s dstcpysegofst);
extern void FEPlan (I32s tielog);
extern I32s HistoInEffect (void);
extern void DispQueryPage (int *querypgidx, size_buf * buf,
        int displinecnt, int num_spec, I32s size_class);
extern void DispSizeQuery (size_buf * buf,
        int num_spec, I32s size_class);
extern size_buf *InitSizeQuery (I32s size_class, int num_spec);
extern void GoSizeQuery (void);
extern void query_species (I32s num);
extern void FESoupImage (FILE * fp, I32s x, I32s y, I32s n);
extern void FEPrintSI (FILE * fp, I32s addr, I32s x, I32s n, I32s sz,
                I32s md);
extern void (*execute) (void);  /* pointer to execute function */
extern void (*decode) (void);  /* pointer to parse function */
extern I8s WriteIOSToSoup (Pcells cp, I32s dest, IOS *ios, I32s *size);
extern void InitIOS (IOS * ios);
extern I8s WriteIOS (Pcells cp, I32s sou);
extern IOS *GetIOSOut (Pcells cp);
extern void FEPrVQ (I8s * data);
extern I32s open_max (void);
extern void GeneticOps (void);
extern void ttime (void);
extern void slicexit (void);
extern void halt (void);
extern I8s issignal (I32s sig);
extern void addsignal (I32s sig, Pcells cp);
extern void remsignal (I32s sig, Pcells cp);
extern void DisplayMenu (int ncols, char *menutitles[],
        int displaywidth, int intrvwidth, int optnowidth,
        int rmargin, int *promptofst);
extern void GoSave (void);
extern void GoShell (void);
extern void GoSaveQuit (void);
extern void GoInfo (void);
extern void GoPlan (void);
extern void GoSizeQuery (void);
extern void GoSizeHist (void);
extern void GoMem (void);
extern void GoGene (void);
extern void GoMisc (void);
extern void GoMiscMore (void);
extern void GoOnLine (void);
extern void GoOffLine (void);
extern void GoHistoLog (void);
extern void GoMicroToggle (void);
extern void GoALComm (void);
extern void TrkCPU (Pcells cp, I32s newcpu, I32s thrdid);
extern void UnTrkCPU (void);
extern void TrkCell (Pcells cp);
extern void UnTrkCell (void);
extern GlIndex EnterGenotype
    (I32s promptline, char *prompttext, I32s *abortflag, I32s genchk);
extern I32s EnterLongVal
    (I32s promptline, char *prompttext, I32s *abortflag);
extern double EnterFloatVal
    (I32s promptline, char *prompttext, I32s *abortflag);
extern void csync (void);
extern void dec1s (void);
extern void dec2s (void);
extern void dec3s (void);
extern void dec4s (void);
extern void dec1d (void);
extern void dec1d1s (void);
extern void dec1d2s (void);
extern void dec2d2s (void);
extern void dec3d2s (void);
extern void dec1d3s (void);
extern void decadr (void);
extern void decjmp (void);
extern void enter (void);
extern void exch (void);
extern void getregs (void);
extern void join (void);
extern void offset (void);
extern void pmovdi (void);
extern void pmovid (void);
extern void pmovii (void);
extern void pnop (void);
extern void ptcall (void);
extern void rolld (void);
extern void rollu (void);
extern void shl (void);
extern void shr (void);
extern void split (void);
extern I32s AllocThrdAnaCpy (MemThrdAnaDat *thrdanadatbuf, I32s cpysegofst);
extern void FreeThrdAnaDatCell (Pcells cp);
extern void ThrdAnaDatDump (void);
void AllocSoupUpdEvent (MemThrdAnaDat *memthrdanadat,
    I32s src, I32s dest);
extern void ThrdAnaDatCollMov (
    I32s srccpysegofst, I32s cpysrc, I32s cpydst);
extern void ThrdAnaTdtBits (I32s thrdanacolflg, I32u bitnum);
extern void ThrdAnaGenExMov (
    I32s thrdanacolflg, I32s srccpysegofst,
    I32s cpysrc, I32s cpydst, I32u whobit);
extern void ThrdAnaGenExUsed (I32s thrdanacolflg, I32s addr);
void extthdcallvlintrvl (Pcells cp, Cpu *cpu);
extern void tieinitvar (void);








#if OPSYS == MACTIE
extern int FEProcessEvent(void);
#endif /* OPSYS == MACTIE */

#ifdef MICRO
extern void Micro_Spy (Pcells cp);
extern void GoBrkMenu (void);
extern void GoBrkSet (void);
extern void DisplayHostCell (
        Pcells cp, char *hostbuf1, char *hostbuf2,
        char *hostbuf3, char *hostbuf4, char *hostbuf5, char *hostbuf6);
extern void MrkSpecRegCol (char *regcol, int regno);
extern void DebugDisplay (Pcells cp);
extern int ChkBrk (Pcells cp);
extern void ChkBrkBd (void);
extern Event Str2Event (char *eventbuf);
extern void RclBrkDat (void);
extern Pcells FindHost (I32s soupaddr, I32s *hosttype);
extern void GoRepeatBrk (void);
extern void ViewSoupStartAddr (void);
extern void DisplaySoupPage (void);
extern void ViewSoupHost
    (I32s soupviewaddr, char *hostbuf1, char *hostbuf2, char *hostbuf3);
extern double CalcAvgPopSizRng (void);
extern void DbgDisplCtrl (Pcells cp);
extern void DispDebuggerScrn (Pcells cp);
extern int CmpEvents (Event event1, Event event2);
extern void DisasmMenu (Pcells cp);
extern void Disasm_Creature (Pcells cp, I32s lineoffset);
extern void Disasm_SpecGenome (I32s lineoffset);
extern void Disasm_Resident (I32s lineoffset);
extern void Disasm_ThrdAnaDatRdy (I32s lineoffset);
extern char PermTempBothSpec
    (I32s lineoffset, char *speclbl, I32s *abortflag);
extern char YNSpec
    (I32s line, I32s col, char *prompt, I32s *abortflag);
extern char CurrOrigSpec (I32s lineoffset, I32s *abortflag);
extern char SummDtlSpec (I32s lineoffset, I32s *abortflag);
extern int ChkPermTemp (int permtempsub, Pcells cp);
extern I8s SzClsGenSpec (I32s promptline, I32s *abortflag);
extern void initrcnttardy (void);
extern void Brk_GivenGen_Offset (void);
extern void Brk_CurCell_Offset (void);
extern void Brk_AbsTimeInst (void);
extern void Brk_IntrvlTimeInst (void);
extern void Brk_GivenParaGivenHost (void);
extern void Brk_PctChgPop (void);
extern void Brk_AnyParaAnyHostTime (void);
extern void Brk_AnyGenGivenTime (void);
extern void Brk_GivenParaAnyHost (void);
extern void Brk_AnyParaGivenHost (void);
extern void Brk_AnyGenSizeRange (void);
extern void Brk_AnyPara_HostSizeRange (void);
extern void Brk_AnyHost_ParaSizeRange (void);
extern void Brk_ThrdAnaDatRdy (void);
#endif /* MICRO */

#ifdef IO
extern void put (void);
extern void puticc (void);
extern void pputicc (void);
extern void get (void);
extern void pget (void);
extern void Write2Get (Pcells cp, I32s value);
extern void Broad2Get (I32s value);
extern I8s ReadFPut (Pcells cp, I32s * value);
extern I8s ReadPGbfVal (PGbf *putgetbuf, I32s *value);
extern void WritePGbfVal (PGbf *putgetbuf, I32s maxpgbufsize);
extern Pcells FindPutCell (Pcells cp, I32s adre);
extern Preg GetFreeIOBuf (PGbf *iobuf, I32s maxbufsize);
extern void FreePGbf (PGbf *pgbf);
extern void SavePGbf (PGbf *pgbf, FILE *ouf);
extern void ReadPGbf (PGbf *pgbf, FILE *inf);
#endif /* IO */

#ifdef SHADOW
extern void regorder (void);
extern void pushst (void);
#endif /* SHADOW */



#ifdef MEM_CHECKER
extern int chkr_stub_getdomainname (char *name, size_t len)
    __asm__ (CHKR_PREFIX("getdomainname"));
#endif /* MEM_CHECKER */

#ifdef EXEINSTSIZTIMSLC
extern void AllocCellGenBits (Pcells pc);
extern void FreeCellGenBits (Pcells cp);
extern void MarkCellGenBitExe (Pcells cp, I32s addr);
extern void ReadCellGenBits (FILE *inf, Pcells cp);
extern void SaveCellGenBits (FILE *ouf, Pcells cp);
#endif /* EXEINSTSIZTIMSLC */


#ifdef MEM_PROF
extern void MemStatReport (void);
extern void InitMemProf (void);
extern void FreeMemProf (void);
extern void MemStats (I32s label, I32s af, I32s size);
extern void MemStatCleanUp (void);
#endif /* MEM_PROF */


extern void TieSigIO (int sig);

#endif /* TIERRA */

#ifdef TIERRA
extern void FEError (I32s errno1, I32s exit, I32s write, char * buff);
extern void tsrand (I32s seed);
extern void ToggleLog (I32s logflag, FILE **loghandle,
   I8s *logname, I32s *logfilpsn);
extern double tdrand (void);
extern void FEPrintf (I32s scr_x, I32s scr_y, I32s scr_a,
    I32s slee, char * buff);
void CtrBufStr (char *buf,int buflen,char *bufstr);
extern void initvar (void);
extern void FEStartup (void);
extern void SetDispVars (void);
extern void FEMenu (void);
void TieSleep (time_t (*starttime)(void), I32s sleepintrvl);
extern void FEBanner (void);
extern void FEStats (void);
extern void SetPlanMSG_Y (void);
extern void FEClear (void);
extern void FEVidInit (I32s mode);
extern I32s FEGetch (I32s x, I32s y);
extern void GoQuit (void);
extern void GoVariable (void);
extern void FEClrmsg (I32s n, I8s * buf);
extern void GoAlter (void);
extern void GoExamine (void);
extern void FEGetStr (I32s x, I32s y);
extern I8s GetAVar (I8s *data, I32s alterflag, I32s MonReq, I32s buflen);
extern void FECeol (I32s n);
extern I32s SubEvent (Event * event1, Event * event2, Event * result);
extern I32s AddEvent (Event * event1, Event * event2, Event * result);
void TierraExit (int status);
void tusleep (unsigned long usec);
void tsleep (unsigned long sec);



#endif /* TIERRA */


#if defined(TIERRA)||defined(ARGTIE)
extern I32s GetAscGen (Pgl g, I8s ifile[]);
extern I32s add_gen (FILE * fp, head_t * head, indx_t ** indx, Pgl gen);
extern I32s Hash (I32s size, FpInst v);
extern void write_head (FILE * fp, head_t * head);
extern void write_indx (FILE * fp, head_t * head, indx_t * indx);
extern void WriteThrdAnaDat (MemThrdAnaDat *thrdanadatbuf, FILE *fp);
extern void WrtThrdAnalysis (FILE *fp, Pgl g,
    double sucsiznslrat, I32s sucsiznsl,
    I32s siznsl, I32s detailrpt, I32s clstrfmt,
    I32s symclstranafmt,
    ThdTsTyArr (*codthdtstyarr)[PLOIDY][NSTRTISTYP],
    I32s exeptrn, I16s *genelkup, GeneDefArr *gendef, I32s spltisana);
#endif /* defined(TIERRA)||defined(ARGTIE) */

#if defined(TIERRA)||defined(ARGTIE)||\
    defined(GENALIGN)||defined(THREADTREE)||\
    defined(PROBE)||defined(SOUPUPDTRC)

extern void enc_size_precomp (void);
extern void GetAMap (I8s * file);
extern head_t read_head (FILE * fp);
extern indx_t *read_indx (FILE * fp, head_t * head);
extern Pgl get_gen (FILE * fp, head_t * head, indx_t * indxn, I32s n);
extern void InitThrdAnaDat (MemThrdAnaDat *thrdanadatbuf);
extern I32s find_gen (indx_t * indx, I8s * gen, I32s n);
extern void ReadGenDef (GeneDefArr *gendef, I16s **genelkup,
    I32s size, I8s *label, I8s *defdir);
extern void AddGenDef (GeneDefArr *gendef,I8s *genname,I8s *gdfcmnt,
    I32s gdfstart,I32s gdfend,I32s gdftyp);
extern void FreeGenDef (GeneDefArr *gendef, I16s **genelkup, I32s size);
extern void BldGenLkup (GeneDefArr *gendef,I16s **genelkup,I32s size);
extern bool_t txdr_head_t (XDR *xdrs, head_t *objp);
extern bool_t txdr_indx_t (XDR *xdrs, indx_t *objp);
extern bool_t txdr_GBGenome (XDR *xdrs, GBGenome *objp);
extern bool_t txdr_GBGenBits (XDR *xdrs, GBGenBits *objp);
extern bool_t txdr_GBindx_t (XDR *xdrs, GBindx_t *objp);
extern void txdr_BaseCallLvlIntrv (XDR *xdrs, BaseCallLvlIntrv *objp);
extern void txdr_IdxThreadDat (XDR *xdrs, IdxThreadDat *objp);
extern void txdr_ThrdAnaEvent (XDR *xdrs, ThrdAnaEvent *objp);
extern void txdr_SoupUpdEvent (XDR *xdrs, SoupUpdEvent *objp);
extern void txdr_FilGenThrdDat (XDR *xdrs, FilGenThrdDat *objp);
extern void txdr_FilInstrThrd (XDR *xdrs, FilInstrThrd *objp);
extern void txdr_FilThrdAnaDat (XDR *xdrs, FilThrdAnaDat *objp);
extern void FreeThrdAnaDat (MemThrdAnaDat *thrdanadatbuf);
extern void ReadThrdAnaDat (MemThrdAnaDat *thrdanadatbuf,
    CalLvlIntByIDArr *calvlintrvlkupid, FILE *fp);
extern I32s InstrXdrWrdSize (I32s instrlen);
extern I32s GenBitsXdrWrdSize (I32s gbitlen);
extern void AllocGenome (Pgl tgl,I32s size);
extern void FreeGenome (Pgl tgl);
extern void AllocGenBits (Pgl tgl,I32s size);
extern void FreeGenBits (Pgl tgl);
extern I32s FilGTaDatSize (FilThrdAnaDat *thrdanadat);
extern void FreeGen (GList * g);
extern FILE *open_ar (I8s * file, I32s size, I32s mode);
extern I32s GTaDatSize (MemThrdAnaDat *thrdanadat);
void FreeAMap (void);

#endif /* defined(TIERRA)||defined(ARGTIE)||
          defined(GENALIGN)||defined(THREADTREE)||
          defined(PROBE)||defined(SOUPUPDTRC) */

#if defined(TIERRA)||defined(ARGTIE)||\
    defined(GENALIGN)||defined(THREADTREE)||\
    defined(PROBE)||defined(SOUPUPDTRC)

extern void GetAMap (I8s * file);
extern time_t tietime (time_t *tloc);
extern int tisatty (int fd);
extern I8s *tgets (I8s *s, I32s size);
extern I8s *getdirnam (I8s *filnam);
extern I32s ByteXdrWrdSize (I32s bytelen);

#endif /* defined(TIERRA)||defined(ARGTIE)||
          defined(GENALIGN)||defined(THREADTREE)||
          defined(PROBE)||
          defined(SOUPUPDTRC) */

#if defined(TIERRA)||defined(PROBE)
extern I8s *Int2Lbl (I32s i);
extern I32s Lbl2Int (I8s * s);
#endif /* defined(TIERRA)||defined(PROBE) */

#if defined(TIERRA)||defined(ARGTIE)||defined(PROBE)
extern void WritAscFile (Pgl g, I8s *file, I32s tarpt,
    double sucsiznslrat, I32s sucsiznsl, I32s siznsl,
    I32s detailrpt, I32s clstrfmt, I32s symclstranafmt,
    I32s exeptrn, I32s *expttsarr, I32s expttsarrcnt,
    I16s *genelkup, GeneDefArr *gendef, I32s spltisana);
extern void WritEcoB (I32u bits, I8s * buf);
#endif /* defined(TIERRA)||defined(ARGTIE)||defined(PROBE) */

#if defined(TIERRA)||defined(ARGTIE)||defined(SOUPUPDTRC)
void Rpt_soup_update_event (FILE *fp, Pgl g, I32s i);
void Rpt_soup_update_event_head (FILE *fp);
void Rpt_Event_List_Offset
    (FILE *fp, I32s offsettype, I32s offset);
#endif /* defined(TIERRA)||defined(ARGTIE)||defined(SOUPUPDTRC) */


#ifdef TIERRA
extern I32s tgettimeofday (struct timeval *tp, struct timezone *tzp);


#ifdef TIEAUDIO
extern struct protoent *tgetprotobyname (I8s *name);
extern I32s tsocket (I32s domain, I32s type, I32s protocol);
extern I32s tbind (I32s s, struct sockaddr *name, I32s namelen);
extern I32s tlisten (I32s s, I32s bklog);
extern I32s taccept (I32s s, struct sockaddr *addr, I32s *addrlen);
extern I32s tclosesocket (I32s fd);
extern I32s tsend (I32s s, I8s *msg, I32s len, I32s flags);
extern I32s tselect (I32s width, fd_set *readfds,
    fd_set *writefds, fd_set *exceptfds, struct timeval *tmeout);
extern I32s tsetsockopt (int s,int level,int optname,
    void *optval, socklen_t optlen);
extern I32s tgethostname (I8s *name, I32s namelen);
extern struct hostent *tgethostbyname (I8s *name);
#endif /* TIEAUDIO */

#ifdef SIGBLOCK
extern void T_sig_int (int sig);
extern void T_sig_read (int sig);
extern void T_sig_write (int sig);
extern void T_sig_info (int sig);
extern void SetSigSet (void);
extern sigset_t TSigBlock (sigset_t value);
extern sigset_t TSigQuery (void);
extern void TSigRelease (sigset_t value);
extern void SetAsyncSkt (int sock);
#ifndef TSysV
extern void TieSignal (I32s sigval, void (*sighndl)());
#else /* TSysV */
extern void TieSignal (I32s sigval, void (*sighndl)(int));
#endif /* TSysV */
#ifdef QRYSIGNALHNDLR
extern __sighandler_t QrySignalHndlr (I32s sigval);
#endif /* QRYSIGNALHNDLR */
#endif /* SIGBLOCK */

#endif /* TIERRA */

#if defined(TIERRA)||defined(ARGTIE)||\
    defined(GENALIGN)||defined(THREADTREE)||\
    defined(PROBE)||\
    defined(SOUPUPDTRC)

extern FILE *tfopen (I8s *filename, I8s *type);
extern I32s tfclose (FILE *filhndl);
extern I32s tftell (FILE *stream);
extern I32s tfflush (FILE *filhndl);
extern I8s *tfgets (I8s *s, I32s n, FILE *filhndl);
extern I32s tseek (FILE * fp, long rpos, int mode);
extern I32s tfread (I8s *ptr, I32s size, I32s n, FILE *stream);
extern I32s tfwrite (I8s *ptr, I32s size, I32s n, FILE *stream);
extern I32s tclose (I32s fd);
extern I32s tfcntl (I32s fd, I32s cmd, I32s arg);
extern I32s tsprintf (char *buf, char *fmt, ...);
extern I32s tfprintf (FILE *buf, const char *fmt, ...);
extern I32s tunlink (I8s *path);
extern I32s tstat (char *path, struct stat *buf);
extern I8s Fp tcalloc (I32u num, I32u siz, I32s label);
extern void tfree (void *ptr, I32s siz, I32s label);
extern void thfree (void *ptr, I32s siz, I32s label);
extern I8s Hp thcalloc (I32u num, I32u siz, I32s label);
extern void *trecalloc (void *ptr, I32u nsiz, I32u osiz, I32s label);
extern void *threcalloc (void *ptr, I32u nsiz, I32u osiz, I32s label);
extern void txdrmem_create (XDR *xdrs, I8s *addr,
    I32u size, enum xdr_op op);
extern void txdr_destroy (XDR *xdrs);
extern I32u txdr_getpos (XDR *xdrs);
extern I32s twrite (I32s fd, char *buf, I32s nbyte);
extern I32s tread (I32s fd, I8s *buf, I32s nbyte);
extern I32s tclose (I32s fd);
extern void porterrmsg (I32s errlbl, char *errmsg, I32s fatal);
extern void InitDynArr (DynArr *dynarr, I32s elsize, I32s indir);
extern I32s AddDynArrEl (DynArr *dynarr, I32s newelem,
   I32s allocincr, I32s memprof1, I32s memprof2);
extern void FreeDynArr (DynArr *dynarr, I32s memprof1, I32s memprof2);
extern void txdr_I32s (XDR *xdrs, I32s *objp);

/**********************************************************************
 * list structure function prototypes
 **********************************************************************/
void InitListHead (ListHead *listheadbuf);
void AddListNode ( ListNode *prevnode, ListNode *addnode);
void RemListNode (ListNode *remnode);
void RemHeadNode (ListHead *listheadbuf);
void AddTailNode (ListHead *listheadbuf, ListNode *listnodebuf);

#endif /* defined(TIERRA)||defined(ARGTIE)||
          defined(GENALIGN)||defined(THREADTREE)||
          defined(PROBE)||
          defined(SOUPUPDTRC) */
#endif /* PROTOTYP_H */
