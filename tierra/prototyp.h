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
extern void WriteSoup (int32_t close_disk);

extern void FEExit (int32_t n);
extern void (*slicer) (void);  /* pointer to slicer function */
extern void ReapCheck (void);
extern void TimeSlice (int32_t size_slice);
extern int32_t FetchDecode (void);
void extcallvlintrvl (Pcells cp, Cpu *cpu);
extern int32_t ThrdAnaCollTst (void);
extern void AllocThrdAnaCod (MemThrdAnaDat *thrdanadatbuf, int32_t addr);
void entcallvlintrvl (void);
void CallLvlIntrvlDevChk (void);
extern void GenExTemp (int32_t adrt, int32_t tsize,
    int32_t tmpcall, int32_t tmpcmplflg);
extern void AllocThrdAnaEvent (MemThrdAnaDat *thrdanadatbuf);
extern void GenExExe (int32_t adrt);
extern void ThrdAnaDatColl (int32_t deathflag, int32_t migrflag, int32_t addr);
extern void IncrementIp (void);
extern void SystemWork (void);

extern uint32_t WhoIs (Pcells Fp cp, int32_t target, int32_t *hoffset);
extern void IncrNPrIp (void);
extern void UpRprIf (Pcells cp);
extern void mutate (void);
extern void extract (int32_t si, int32_t virtextr, int32_t gi, int32_t tadatrdy);
extern void FreeDynMem (void);
extern void ReadDynMem (void);
extern void HostMapSync (Pcells cp);
extern void ObsArgs (int *argc, char *argv[]);
extern void MsArgs (int *argc, char *argv[]);
extern int MsStart (void);
extern bool MsOn (void);
extern bool MsDone (void);
extern void MsSeed (int32_t *seed);
extern bool MsEmigrate (Pcells nc);
extern int32_t MsDivideTarget (int32_t addr);
extern bool MsShipDaughter (Pcells nc, int32_t to);
extern void MsTick (void);
extern void MsCellInit (Pcells cp);
extern void MsRequestStop (void);
extern bool MsWorldOffset (int64_t *off);
extern uint32_t MsMigration (uint64_t *to, uint64_t *from, uint32_t *self,
    uint32_t *ep);
extern void getip (void);
extern void getipp (void);
extern void migrate (void);
extern void tpingsnd (void);
extern void tpingrec (void);
extern int ObsStart (void);
extern void ObsTick (void);
extern void ObsSizePop (int32_t size);
extern void ObsEco (uint32_t kind, uint32_t f0, uint32_t f1, uint32_t f2,
    uint32_t f3, uint32_t f4);
extern bool ObsEcoWanted (void);
extern bool ObsQuit (void);
extern uint64_t ObsOrigin (int32_t size, int32_t gi);
extern void ObsEvent (uint32_t kind, int32_t psize, const int8_t *plabel,
    uint64_t porigin, int32_t csize, const int8_t *clabel, uint64_t corigin);
extern int AlterVar (int8_t *line, int32_t buflen);
/* experiment.c, s1a.c (self-improvement sketch, X2-X4, X8, S1-A) */
extern bool ExpOn;
extern uint64_t ExpWork;
#define WORLD_NTASK 9
enum { EXP_MOVIX, EXP_MOVIXNZ, EXP_RNDD, EXP_INP, EXP_OUT, EXP_TASK0,
    /* ecology E (ecology.c, docs/ecology-sketch.md) */
    EXP_SPLIT = EXP_TASK0 + WORLD_NTASK, EXP_JOIN, EXP_DIVC, EXP_DIVCJOIN,
    EXP_DIVCFULL, EXP_COLDEATH, EXP_COLDEAD, EXP_LAY, EXP_ARTREAP,
    EXP_ARTUSE, EXP_TAKE, EXP_TAKEN, EXP_TAKECELL, EXP_TAKEART,
    EXP_TAKEDEAD, EXP_TRY, EXP_TRYHIT, EXP_TRYSTEP,
    EXP_NCOUNT6,    /* the counters of checkpoint versions 5 and 6 */
    /* S1a (s1nn.c): where nnx found its weights */
    EXP_NNXOWN = EXP_NCOUNT6, EXP_NNXDAU, EXP_NNXCELL, EXP_NNXFREE,
    EXP_NCOUNT };
extern uint64_t ExpCount[EXP_NCOUNT];
extern void ExpInit (void);
extern void ExpSeed (int32_t seed);
extern uint64_t ExpDraw (void);
extern int32_t ExpRunM (void);
extern uint64_t ExpStreamState (void);
extern void ExpSetState (uint64_t work, uint64_t stream);
extern void MovCopy (int32_t NumBytes, int32_t xmask);
extern void movix (void);
extern void movixsham (void);
extern void prndD (void);
extern void rndD (void);
extern void rndDsham (void);
extern void pnnx (void);
extern void nnx (void);
extern void nnxsham (void);
extern int32_t NnxOut (int32_t w, int32_t s);
extern int32_t NnxVar (const int8_t *data, int32_t alterflag,
    int32_t MonReq);
extern void NnxInit (void);
extern void NnxWriteVars (FILE *ouf);
extern int32_t NnxS1, NnxS2, NnxT;
extern bool NnxOn;
/* world.c (world W, docs/world-sketch.md) */
typedef struct
{   uint32_t in[3];     /* inputs */
    uint8_t next;       /* next input for inp */
    uint8_t outs;       /* out checks used */
    uint16_t done;      /* bit t: task t done */
    uint8_t used;       /* the record belongs to a live cell */
} WCell;
extern bool WorldOn;
extern bool WorldSham;
extern int32_t WorldBits, WorldOutMax, WorldMeritMax;
extern int64_t WorldPeriod, WorldOffset;
extern int32_t WorldFactor[WORLD_NTASK];
extern int32_t WorldInflow, WorldPoolMax, WorldTakeDiv;
extern void WorldInit (void);
extern void WorldPoolTake (WCell *w, uint32_t got);
extern uint32_t WorldGain (const WCell *w, int t);
extern int64_t WorldPool (int t);
extern void WorldPoolWrite (void (*u16)(uint16_t), void (*u32)(uint32_t),
    void (*u64)(uint64_t), void (*bytes)(const void *, size_t));
extern void WorldPoolRead (uint16_t (*u16)(void), uint32_t (*u32)(void),
    uint64_t (*u64)(void), void (*fail)(const char *));
extern WCell *WorldCell (uint32_t a, uint32_t i);
extern uint32_t WorldMatch (const WCell *w, uint32_t v);
extern WCell *WorldCellNew (uint32_t a, uint32_t i);
extern void WorldBirth (uint32_t a, uint32_t i);
extern uint32_t WorldRewarded (void);
extern int64_t WorldPhase (void);
extern int32_t WorldMerit (Pcells cp);
extern int32_t WorldSlice (int32_t size_slice);
extern uint32_t WorldCheck (WCell *w, uint32_t v);
extern int32_t WorldVar (const int8_t *data, int32_t alterflag,
    int32_t MonReq);
extern void WorldWriteVars (FILE *ouf);
extern const char *WorldTaskName (int t);
extern void nand (void);
extern void inp (void);
extern void out (void);
extern void outsham (void);
/* ecology.c (ecology E, docs/ecology-sketch.md) */
#define ECO_MEMBERS 16      /* the largest ColonyMax */
enum { ECO_NONE, ECO_CELL, ECO_ARTIFACT };
typedef struct
{   uint8_t kind;           /* ECO_NONE, ECO_CELL, ECO_ARTIFACT */
    uint8_t nmem;           /* founder: members, itself included */
    uint16_t uni;           /* founder: union of the colony's tasks */
    uint32_t colony;        /* cell: slot of its colony's founder, plus 1 */
    uint32_t serial;        /* founder or artifact: serial number */
    uint32_t mem[ECO_MEMBERS];  /* founder: member slots, mem[0] itself */
    uint32_t uses;          /* artifact: uses so far */
    uint64_t laid;          /* artifact: ExpWork when laid */
    uint64_t lastuse;       /* artifact: ExpWork of the last use */
    int32_t lsize;          /* artifact: genotype of the layer */
    int8_t llabel[4];
    uint32_t hash;          /* artifact: FNV-1a 32 of its code */
    uint32_t id;            /* cell: identity, from 1 (ED29) */
    uint32_t lslot, lid;    /* artifact: the layer's slot and identity */
    uint32_t royalties;     /* artifact: tasks credited to the layer */
    uint32_t shields;       /* artifact: uses that moved the layer down */
    uint8_t agora;          /* artifact: an agora entry (agora.c) */
    uint8_t origin;         /* agora entry: the soup that published it */
    uint8_t promoted;       /* own artifact: published to the agora (A3) */
    uint32_t aid;           /* agora entry: its number in every soup */
} ECell;
extern bool EcoOn, EcoColonies, EcoArtifacts;
extern int32_t ColonyMax, TakeMax, TryMax, ArtDiscount, MaxCellSize,
    ArtUseDown, ArtUseOnce;
extern void EcoEpoch (void);
extern bool EcoArtFree (int32_t ip);
extern bool EcoRamIn (int32_t a);
extern int32_t EcoRamFind (int32_t o, int32_t s);
extern int32_t EcoRamReserved (void);
extern void EcoRamWrite (void (*u64)(uint64_t),
    void (*bytes)(const void *, size_t));
extern void EcoRamRead (uint64_t (*u64)(void));
extern int32_t RamSize, RamDiscount;
extern void EcoInit (void);
extern ECell *EcoCell (uint32_t a, uint32_t i);
extern ECell *EcoCellNew (uint32_t a, uint32_t i);
extern void EcoBirth (uint32_t a, uint32_t i);
extern void EcoReset (void);
extern ECell *EcoOf (Pcells cp);
extern ECell *EcoColonyOf (Pcells cp);
extern uint16_t EcoTasks (Pcells cp);
extern void EcoCredit (Pcells cp, uint32_t got);
extern void EcoTaskGains (Pcells cp, uint32_t g[WORLD_NTASK]);
extern bool EcoDivc;
extern Pcells EcoEntry (Pcells cp);
extern bool EcoMember (Pcells cp);
extern int32_t EcoReapLen (void);
extern void EcoUpRpr (Pcells cp);
extern void EcoDownRpr (Pcells cp);
extern bool EcoNear (Pcells cr, int32_t ll, int32_t ul);
extern bool EcoReapColony (Pcells cr, int32_t code);
extern bool EcoQuiet;
extern int32_t EcoArtNum (void);
extern bool EcoIsArt (Pcells cp);
extern bool EcoReapArtifact (Pcells cr);
extern void EcoUse (int32_t ip, int32_t oip);
extern void EcoRoyalty (Pcells cp, uint32_t got);
extern uint32_t EcoLayerSlot (const ECell *e);
extern bool EcoLazyExempt (Pcells cp);
extern bool EcoJoins (Pcells cp);
extern void EcoDivided (Pcells cp, Pcells nc, bool join);
extern void EcoCheckpointCheck (void (*fail)(const char *));
extern Pcells EcoAgoraRecord (Mem m, uint32_t aid, uint32_t origin);
/* agora.c (the agora, docs/agora-sketch.md) */
extern bool AgoraOn, AgoraSham, AgoraFresh;
extern int32_t AgoraSize, AgoraMaxEntries, AgoraPromote, AgoraHalfLife,
    AgoraFloor;
extern void AgoraConfigure (uint32_t size, uint32_t entries,
    uint32_t promote, uint32_t halflife, uint32_t floor, bool sham,
    uint32_t nsoups, uint32_t me);
extern int32_t AgoraReserved (void);
extern bool AgoraIn (int32_t a);
extern void AgoraStart (const char (*seed)[32], uint32_t nseed);
extern void AgoraRestore (void);
extern int32_t AgoraFind (int32_t o, int32_t s);
extern void AgoraUsed (uint32_t aid);
extern uint64_t AgoraHash (void);
extern void AgoraMismatch (void);
extern void AgoraEpoch (void);
extern void AgoraCheckpointWrite (void (*u32)(uint32_t),
    void (*u64)(uint64_t), void (*bytes)(const void *, size_t));
extern int32_t AgoraEntries (void);
extern Pcells AgoraRecord (int32_t k);
extern bool AgoraEntry (int32_t k, uint32_t *aid, uint32_t *origin,
    int32_t *place, int32_t *size, uint64_t *u, uint64_t *usesum);
extern void MsAgoraStart (void);
extern bool MsTourneyOn (void);
extern void MsTourneyUse (uint32_t origin);
extern int32_t AgoraUses (uint32_t *uses, int32_t max);
extern void EcoPromote (int (*pub)(const Instruction *c, int32_t n,
    uint32_t h));
extern void EcoAgoraFree (Pcells ar);
extern void AgoraFrame (void *ctx, void (*w32)(void *, uint32_t),
    void (*w64)(void *, uint64_t));
extern int32_t EcoVar (const int8_t *data, int32_t alterflag,
    int32_t MonReq);
extern void EcoWriteVars (FILE *ouf);
extern void EcoSummary (uint32_t *colonies, uint32_t *members,
    uint32_t *artifacts, uint32_t *artmem);
extern void EcoCheckpointWrite (void (*u8)(uint8_t), void (*u16)(uint16_t),
    void (*u32)(uint32_t), void (*u64)(uint64_t),
    void (*bytes)(const void *, size_t));
extern void EcoCheckpointRead (uint8_t (*u8)(void), uint16_t (*u16)(void),
    uint32_t (*u32)(void), uint64_t (*u64)(void),
    void (*bytes)(void *, size_t), void (*fail)(const char *));
extern void divc (void);
extern void divcsham (void);
extern void lay (void);
extern void laysham (void);
extern void take (void);
extern void takesham (void);
extern void tryins (void);
extern void trysham (void);
extern void ptake (void);
extern void ptry (void);
extern void HostMapQueue (Pcells cp, bool inq);
extern void HostMapRebuild (void);
extern void HostMapFree (void);
extern Pcells HostMapFind (int32_t soupaddr, int32_t *hosttype);
extern void CheckpointWrite (const char *name);
extern void CheckpointRead (const char *name);
extern void CheckpointStats (void);
extern void ReadGeneBank (void);
extern void stats (void);
extern void plan (void);
extern int32_t reaper (int32_t ex, int32_t sad, int32_t extrmcod);
extern void InitDeadMem (int32_t start, int32_t size, int32_t type);
extern void ReapCell (Pcells cr, int32_t extrmcod);
extern void MutBookeep (int32_t i,int32_t instrflg,
    Pcells **clist,int32_t *nclist);
extern void CellMutBookeep (Pcells *clist,int32_t nclist);
void extcelcallvlintrvl (Pcells cp);
extern int32_t ThrdAnaCollDone (Pcells tc, int32_t deathflag, int32_t migrflag);
extern void ThrdAnaDatSave (Pcells tc);
extern void MemDealloc (int32_t x, int32_t y);
extern void IncrSliceQueue (void);
extern void DecrSliceQueue (void);
extern void EntBotSlicer (Pcells nc);
extern void UpReaper (Pcells cp);
extern void DownReaper (Pcells cp);
extern void DownReperIf (Pcells cp);
extern void EntBotReaper (Pcells cp);
extern void RmvFrmReaper (Pcells cp);
extern void RmvFrmSlicer (Pcells rc);
extern void InitCell (int32_t ar, int32_t ci, Pcells cp);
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
extern void TmplAdd (int32_t si, TmpList * tl);
extern void TmplRem (int32_t si, TmpList * tl);

extern void ChangeGeneBnker (int32_t gb);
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
extern GList *GetAGen (int8_t * crit);
extern GList *GetAGenExt (int8_t * crit, int8_t * ext);
extern int8_t IsFree (int32_t x);
extern int32_t MemAlloc (int32_t size, int32_t pref, int32_t tol);
extern void MemInit (void);
extern Pcells Inject (FpInst g, int32_t size, Mem mg,
        int32_t sad, int32_t tol, int32_t disk, float *rrpi,
        int32_t immigrant, uint32_t immsrcnode);
extern int32_t InjectFromBank
    (int8_t * crit, int32_t sad, int32_t tol, int32_t injectnum);
extern Pcells GetFreeCell (void);
extern void GBGarbageCollect (void);
extern void CellsGarbageCollect (void);
extern void VerifyGB (int32_t zeropopchk, int32_t cellgbgenchk);
extern void VerifyGQ (Pgl g);
extern void SavGeneBank (void);
extern void SavDynMem (void);
extern void DivideBookeep (Pcells mc, Pcells ne, int32_t eject);
extern void DivGenBook (Pcells cp, Event InstExe,
        int32_t reaped, int32_t mom, int32_t same, int32_t disk, int32_t mutflag);
extern void OutDisk (int32_t bd, int32_t size, int8_t label[4]);
extern void ReapGenBook (Pcells cp, int32_t mutflag);
extern void CalcAverages (void);
extern void CalcSoupMaxes (void);
extern void CalcSoupStats (void);
extern void CalcGBMaxes (SList Fp Fp lsl, int32_t lsiz_sl);
extern void CalcGBStats (SList Fp Fp lsl, int32_t lsiz_sl);
extern void CalcTimeSoup (void);
extern SList Fp Fp MkGBFromSoup (int32_t * lsiz_sl, SList Fp Fp Fp lsl,
        int32_t flag);
extern void FreeGB (SList Fp Fp Fp lsl, int32_t * lsiz_sl);
extern void GetGenList (int32_t flags);
extern void InitGList (Pgl g, int32_t si, int32_t gi, int32_t size);
extern void CheckGenotype (Dem * cd, int32_t flags, int32_t * lsiz_sl,
        SList Fp Fp Fp lsl);
extern int gc (void);
extern int8_t IsNewSize (int32_t si, int32_t lsiz_sl, SList Fp Fp lsl);
extern void NewSize (Dem * cd, int32_t flags, int32_t * lsiz_sl,
        SList Fp Fp Fp lsl);
extern int32_t IsInGenQueue (
    Dem * cd, int32_t hash, SList Fp Fp lsl, int32_t flags);
extern int32_t IsInGenBank (Dem * cd, int32_t hash, int32_t flags,
        SList Fp Fp lsl);
extern void ChangeTrack (int8_t *track);
extern int32_t NewGenotype (Dem * cd, int32_t hash, SList Fp Fp lsl, int32_t flags);
extern int8_t IsSameGen (int32_t size, FpInst g1, FpInst g2);
extern void AdjCtrlVars (void);
extern void CalcFlawRates (void);
extern void gq_add (GList * p);
extern void gq_movtop (GList * p);
extern int8_t gq_swap (void);
extern void gq_rem (GList * p);
extern GList *gq_read (int si, int gi);
extern void printq (void);
extern void IncrLbl (int8_t * lbln, int8_t * lblo);
extern void MaxLbl (int8_t * lbl, int8_t * s);
extern void DelGenFile (Pgl tgl);
extern int8_t WritGenFile (Pgl g, int8_t file[]);
extern int32_t GetGenFormat (Pgl g, int8_t file[]);
extern void Ascii2Ebcdic (int8_t * s);
extern void Ebcdic2Ascii (int8_t * s);
extern void SetBit (uint32_t * seed, uint32_t bit, uint32_t value);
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
extern int32_t mal (int32_t *sug_addr, int32_t sug_size, int32_t mode);
extern void malchm (void);
extern void divide (void);
extern void CheckCells (void);
extern int32_t flaw (void);
extern int32_t ctemplate (int32_t * f, int32_t * b, int32_t * slim, int8_t * mode,
        int32_t tz, int32_t dir, int32_t tmpcall);
extern int8_t IsPriv (Pcells cp, int32_t a);
extern int8_t IsBitPriv (Pcells cp, int32_t a, int32_t mode);
#ifdef EXECPROT
extern int8_t PrivExec (Pcells cp, int32_t a);
#endif /* EXECPROT */
#ifdef WRITEPROT
extern int8_t PrivWrite (Pcells cp, int32_t a);
#endif /* WRITEPROT */
#ifdef READPROT
extern int8_t PrivRead (Pcells cp, int32_t a);
extern int8_t PrivReadRange (Pcells cp, int32_t from, int32_t to);
#endif /* READPROT */
extern int8_t IsInsideCell (Pcells cp, int32_t a);
extern void WhichCell (int32_t a, Pcells Fp wce, int8_t * md);
extern void SlicerPhoton (void);
extern int32_t PhotonFit (int32_t a, Instruction * PhotonInst, int32_t PhotonSize);
extern int32_t PhotonSlide (int32_t a, Instruction * PhotonInst, int32_t PhotonSize,
        int32_t PhotonWidth);
extern void PhotonTranslate (Instruction * PhotonInst, int8_t * PhotonWord);
extern void SlicerQueue (void);
extern void RanSlicerQueue (void);
extern void mut_site (HpInst s, int32_t track);
extern void StupGenLists (void);
extern void GetNewSoup (void);
extern void GetOldSoup (FILE * inf);
extern void GenExMov (int32_t to, int32_t from,
    int32_t srccpysegofst, int32_t dstcpysegofst);
extern void FEPlan (int32_t tielog);
extern int32_t HistoInEffect (void);
extern void DispQueryPage (int *querypgidx, size_buf * buf,
        int displinecnt, int num_spec, int32_t size_class);
extern void DispSizeQuery (size_buf * buf,
        int num_spec, int32_t size_class);
extern size_buf *InitSizeQuery (int32_t size_class, int num_spec);
extern void GoSizeQuery (void);
extern void query_species (int32_t num);
extern void FESoupImage (FILE * fp, int32_t x, int32_t y, int32_t n);
extern void FEPrintSI (FILE * fp, int32_t addr, int32_t x, int32_t n, int32_t sz,
                int32_t md);
extern void (*execute) (void);  /* pointer to execute function */
extern void (*decode) (void);  /* pointer to parse function */
extern int8_t WriteIOSToSoup (Pcells cp, int32_t dest, IOS *ios, int32_t *size);
extern void InitIOS (IOS * ios);
extern int8_t WriteIOS (Pcells cp, int32_t sou);
extern IOS *GetIOSOut (Pcells cp);
extern void FEPrVQ (int8_t * data);
extern int32_t open_max (void);
extern void GeneticOps (void);
extern void ttime (void);
extern void slicexit (void);
extern void halt (void);
extern int8_t issignal (int32_t sig);
extern void addsignal (int32_t sig, Pcells cp);
extern void remsignal (int32_t sig, Pcells cp);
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
extern void TrkCPU (Pcells cp, int32_t newcpu, int32_t thrdid);
extern void UnTrkCPU (void);
extern void TrkCell (Pcells cp);
extern void UnTrkCell (void);
extern GlIndex EnterGenotype
    (int32_t promptline, char *prompttext, int32_t *abortflag, int32_t genchk);
extern int32_t EnterLongVal
    (int32_t promptline, char *prompttext, int32_t *abortflag);
extern double EnterFloatVal
    (int32_t promptline, char *prompttext, int32_t *abortflag);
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
extern int32_t AllocThrdAnaCpy (MemThrdAnaDat *thrdanadatbuf, int32_t cpysegofst);
extern void FreeThrdAnaDatCell (Pcells cp);
extern void ThrdAnaDatDump (void);
void AllocSoupUpdEvent (MemThrdAnaDat *memthrdanadat,
    int32_t src, int32_t dest);
extern void ThrdAnaDatCollMov (
    int32_t srccpysegofst, int32_t cpysrc, int32_t cpydst);
extern void ThrdAnaTdtBits (int32_t thrdanacolflg, uint32_t bitnum);
extern void ThrdAnaGenExMov (
    int32_t thrdanacolflg, int32_t srccpysegofst,
    int32_t cpysrc, int32_t cpydst, uint32_t whobit);
extern void ThrdAnaGenExUsed (int32_t thrdanacolflg, int32_t addr);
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
extern Pcells FindHost (int32_t soupaddr, int32_t *hosttype);
extern void GoRepeatBrk (void);
extern void ViewSoupStartAddr (void);
extern void DisplaySoupPage (void);
extern void ViewSoupHost
    (int32_t soupviewaddr, char *hostbuf1, char *hostbuf2, char *hostbuf3);
extern double CalcAvgPopSizRng (void);
extern void DbgDisplCtrl (Pcells cp);
extern void DispDebuggerScrn (Pcells cp);
extern int CmpEvents (Event event1, Event event2);
extern void DisasmMenu (Pcells cp);
extern void Disasm_Creature (Pcells cp, int32_t lineoffset);
extern void Disasm_SpecGenome (int32_t lineoffset);
extern void Disasm_Resident (int32_t lineoffset);
extern void Disasm_ThrdAnaDatRdy (int32_t lineoffset);
extern char PermTempBothSpec
    (int32_t lineoffset, char *speclbl, int32_t *abortflag);
extern char YNSpec
    (int32_t line, int32_t col, char *prompt, int32_t *abortflag);
extern char CurrOrigSpec (int32_t lineoffset, int32_t *abortflag);
extern char SummDtlSpec (int32_t lineoffset, int32_t *abortflag);
extern int ChkPermTemp (int permtempsub, Pcells cp);
extern int8_t SzClsGenSpec (int32_t promptline, int32_t *abortflag);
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
extern void Write2Get (Pcells cp, int32_t value);
extern void Broad2Get (int32_t value);
extern int8_t ReadFPut (Pcells cp, int32_t * value);
extern int8_t ReadPGbfVal (PGbf *putgetbuf, int32_t *value);
extern void WritePGbfVal (PGbf *putgetbuf, int32_t maxpgbufsize);
extern Pcells FindPutCell (Pcells cp, int32_t adre);
extern Preg GetFreeIOBuf (PGbf *iobuf, int32_t maxbufsize);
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
extern void MarkCellGenBitExe (Pcells cp, int32_t addr);
extern void ReadCellGenBits (FILE *inf, Pcells cp);
extern void SaveCellGenBits (FILE *ouf, Pcells cp);
#endif /* EXEINSTSIZTIMSLC */


#ifdef MEM_PROF
extern void MemStatReport (void);
extern void InitMemProf (void);
extern void FreeMemProf (void);
extern void MemStats (int32_t label, int32_t af, int32_t size);
extern void MemStatCleanUp (void);
#endif /* MEM_PROF */


extern void TieSigIO (int sig);

#endif /* TIERRA */

#ifdef TIERRA
extern void FEError (int32_t errno1, int32_t exit, int32_t write, char * buff);
extern void tsrand (int32_t seed);
extern void ToggleLog (int32_t logflag, FILE **loghandle,
   int8_t *logname, int32_t *logfilpsn);
extern double tdrand (void);
extern void FEPrintf (int32_t scr_x, int32_t scr_y, int32_t scr_a,
    int32_t slee, char * buff);
void CtrBufStr (char *buf, size_t bufsiz, int buflen, char *bufstr);
extern void initvar (void);
extern void FEStartup (void);
extern void SetDispVars (void);
extern void FEMenu (void);
void TieSleep (time_t (*starttime)(void), int32_t sleepintrvl);
extern void FEBanner (void);
extern void FEStats (void);
extern void SetPlanMSG_Y (void);
extern void FEClear (void);
extern void FEVidInit (int32_t mode);
extern int32_t FEGetch (int32_t x, int32_t y);
extern void GoQuit (void);
extern void GoVariable (void);
extern void FEClrmsg (int32_t n, int8_t * buf);
extern void GoAlter (void);
extern void GoExamine (void);
extern void FEGetStr (int32_t x, int32_t y);
extern int8_t GetAVar (int8_t *data, int32_t alterflag, int32_t MonReq, int32_t buflen);
extern void FECeol (int32_t n);
extern int32_t SubEvent (Event * event1, Event * event2, Event * result);
extern int32_t AddEvent (Event * event1, Event * event2, Event * result);
void TierraExit (int status);
void tusleep (unsigned long usec);
void tsleep (unsigned long sec);



#endif /* TIERRA */


#if defined(TIERRA)||defined(ARGTIE)
extern int32_t GetAscGen (Pgl g, int8_t ifile[]);
extern int32_t add_gen (FILE * fp, head_t * head, indx_t ** indx, Pgl gen);
extern int32_t Hash (int32_t size, FpInst v);
extern void write_head (FILE * fp, head_t * head);
extern void write_indx (FILE * fp, head_t * head, indx_t * indx);
extern void WriteThrdAnaDat (MemThrdAnaDat *thrdanadatbuf, FILE *fp);
extern void WrtThrdAnalysis (FILE *fp, Pgl g,
    double sucsiznslrat, int32_t sucsiznsl,
    int32_t siznsl, int32_t detailrpt, int32_t clstrfmt,
    int32_t symclstranafmt,
    ThdTsTyArr (*codthdtstyarr)[PLOIDY][NSTRTISTYP],
    int32_t exeptrn, int16_t *genelkup, GeneDefArr *gendef, int32_t spltisana);
#endif /* defined(TIERRA)||defined(ARGTIE) */

#if defined(TIERRA)||defined(ARGTIE)||\
    defined(GENALIGN)||defined(THREADTREE)||\
    defined(PROBE)||defined(SOUPUPDTRC)

extern void enc_size_precomp (void);
extern void GetAMap (int8_t * file);
extern head_t read_head (FILE * fp);
extern indx_t *read_indx (FILE * fp, head_t * head);
extern Pgl get_gen (FILE * fp, head_t * head, indx_t * indxn, int32_t n);
extern void InitThrdAnaDat (MemThrdAnaDat *thrdanadatbuf);
extern int32_t find_gen (indx_t * indx, int8_t * gen, int32_t n);
extern void ReadGenDef (GeneDefArr *gendef, int16_t **genelkup,
    int32_t size, int8_t *label, int8_t *defdir);
extern void AddGenDef (GeneDefArr *gendef,int8_t *genname,int8_t *gdfcmnt,
    int32_t gdfstart,int32_t gdfend,int32_t gdftyp);
extern void FreeGenDef (GeneDefArr *gendef, int16_t **genelkup, int32_t size);
extern void BldGenLkup (GeneDefArr *gendef,int16_t **genelkup,int32_t size);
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
extern int32_t InstrXdrWrdSize (int32_t instrlen);
extern int32_t GenBitsXdrWrdSize (int32_t gbitlen);
extern void AllocGenome (Pgl tgl,int32_t size);
extern void FreeGenome (Pgl tgl);
extern void AllocGenBits (Pgl tgl,int32_t size);
extern void FreeGenBits (Pgl tgl);
extern int32_t FilGTaDatSize (FilThrdAnaDat *thrdanadat);
extern void FreeGen (GList * g);
extern FILE *open_ar (int8_t * file, int32_t size, int32_t mode);
extern int32_t GTaDatSize (MemThrdAnaDat *thrdanadat);
void FreeAMap (void);

#endif /* defined(TIERRA)||defined(ARGTIE)||
          defined(GENALIGN)||defined(THREADTREE)||
          defined(PROBE)||defined(SOUPUPDTRC) */

#if defined(TIERRA)||defined(ARGTIE)||\
    defined(GENALIGN)||defined(THREADTREE)||\
    defined(PROBE)||defined(SOUPUPDTRC)

extern void GetAMap (int8_t * file);
extern time_t tietime (time_t *tloc);
extern int tisatty (int fd);
extern int8_t *tgets (int8_t *s, int32_t size);
extern int8_t *getdirnam (int8_t *filnam);
extern int32_t ByteXdrWrdSize (int32_t bytelen);

#endif /* defined(TIERRA)||defined(ARGTIE)||
          defined(GENALIGN)||defined(THREADTREE)||
          defined(PROBE)||
          defined(SOUPUPDTRC) */

#if defined(TIERRA)||defined(PROBE)
extern int8_t *Int2Lbl (int32_t i);
extern int32_t Lbl2Int (int8_t * s);
#endif /* defined(TIERRA)||defined(PROBE) */

#if defined(TIERRA)||defined(ARGTIE)||defined(PROBE)
extern void WritAscFile (Pgl g, int8_t *file, int32_t tarpt,
    double sucsiznslrat, int32_t sucsiznsl, int32_t siznsl,
    int32_t detailrpt, int32_t clstrfmt, int32_t symclstranafmt,
    int32_t exeptrn, int32_t *expttsarr, int32_t expttsarrcnt,
    int16_t *genelkup, GeneDefArr *gendef, int32_t spltisana);
extern void WritEcoB (uint32_t bits, int8_t * buf);
#endif /* defined(TIERRA)||defined(ARGTIE)||defined(PROBE) */

#if defined(TIERRA)||defined(ARGTIE)||defined(SOUPUPDTRC)
void Rpt_soup_update_event (FILE *fp, Pgl g, int32_t i);
void Rpt_soup_update_event_head (FILE *fp);
void Rpt_Event_List_Offset
    (FILE *fp, int32_t offsettype, int32_t offset);
#endif /* defined(TIERRA)||defined(ARGTIE)||defined(SOUPUPDTRC) */


#ifdef TIERRA
extern int32_t tgettimeofday (struct timeval *tp, struct timezone *tzp);


#ifdef TIEAUDIO
extern struct protoent *tgetprotobyname (int8_t *name);
extern int32_t tsocket (int32_t domain, int32_t type, int32_t protocol);
extern int32_t tbind (int32_t s, struct sockaddr *name, int32_t namelen);
extern int32_t tlisten (int32_t s, int32_t bklog);
extern int32_t taccept (int32_t s, struct sockaddr *addr, socklen_t *addrlen);
extern int32_t tclosesocket (int32_t fd);
extern int32_t tsend (int32_t s, int8_t *msg, int32_t len, int32_t flags);
extern int32_t tselect (int32_t width, fd_set *readfds,
    fd_set *writefds, fd_set *exceptfds, struct timeval *tmeout);
extern int32_t tsetsockopt (int s,int level,int optname,
    void *optval, socklen_t optlen);
extern int32_t tgethostname (int8_t *name, int32_t namelen);
extern struct hostent *tgethostbyname (int8_t *name);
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
extern void TieSignal (int32_t sigval, void (*sighndl)());
#else /* TSysV */
extern void TieSignal (int32_t sigval, void (*sighndl)(int));
#endif /* TSysV */
#ifdef QRYSIGNALHNDLR
extern __sighandler_t QrySignalHndlr (int32_t sigval);
#endif /* QRYSIGNALHNDLR */
#endif /* SIGBLOCK */

#endif /* TIERRA */

#if defined(TIERRA)||defined(ARGTIE)||\
    defined(GENALIGN)||defined(THREADTREE)||\
    defined(PROBE)||\
    defined(SOUPUPDTRC)

extern FILE *tfopen (int8_t *filename, int8_t *type);
extern int32_t tfclose (FILE *filhndl);
extern int32_t tftell (FILE *stream);
extern int32_t tfflush (FILE *filhndl);
extern int8_t *tfgets (int8_t *s, int32_t n, FILE *filhndl);
extern int32_t tseek (FILE * fp, long rpos, int mode);
extern int32_t tfread (int8_t *ptr, int32_t size, int32_t n, FILE *stream);
extern int32_t tfwrite (int8_t *ptr, int32_t size, int32_t n, FILE *stream);
extern int32_t tclose (int32_t fd);
extern int32_t tfcntl (int32_t fd, int32_t cmd, int32_t arg);
[[gnu::format(printf, 3, 4)]]
extern int32_t tsnprintf (void *buf, size_t size, const char *fmt, ...);
extern char *tstrcpy (void *dst, const void *src, size_t size);
extern int32_t tfprintf (FILE *buf, const char *fmt, ...);
extern int32_t tunlink (int8_t *path);
extern int32_t tstat (char *path, struct stat *buf);
[[nodiscard]] extern int8_t Fp tcalloc (uint32_t num, uint32_t siz, int32_t label);
extern void tfree (void *ptr, int32_t siz, int32_t label);
extern void thfree (void *ptr, int32_t siz, int32_t label);
[[nodiscard]] extern int8_t Hp thcalloc (uint32_t num, uint32_t siz, int32_t label);
[[nodiscard]] extern void *trecalloc (void *ptr, uint32_t nsiz, uint32_t osiz, int32_t label);
[[nodiscard]] extern void *threcalloc (void *ptr, uint32_t nsiz, uint32_t osiz, int32_t label);
extern void txdrmem_create (XDR *xdrs, int8_t *addr,
    uint32_t size, enum xdr_op op);
extern void txdr_destroy (XDR *xdrs);
extern uint32_t txdr_getpos (XDR *xdrs);
extern int32_t twrite (int32_t fd, char *buf, int32_t nbyte);
extern int32_t tread (int32_t fd, int8_t *buf, int32_t nbyte);
extern int32_t tclose (int32_t fd);
extern void porterrmsg (int32_t errlbl, char *errmsg, int32_t fatal);
extern void InitDynArr (DynArr *dynarr, int32_t elsize, int32_t indir);
extern int32_t AddDynArrEl (DynArr *dynarr, int32_t newelem,
   int32_t allocincr, int32_t memprof1, int32_t memprof2);
extern void FreeDynArr (DynArr *dynarr, int32_t memprof1, int32_t memprof2);
extern void txdr_I32s (XDR *xdrs, int32_t *objp);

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
