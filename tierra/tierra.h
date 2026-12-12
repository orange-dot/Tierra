/* tierra.h 30-3-98 */
/* type, structure and function definitions for the Tierra Simulator */
/* Tierra Simulator V5.0: Copyright (c) 1991 - 1998 */
/* Tom Ray & Virtual Life */

/*
 * tierra_h_sccsid: @(#)tierra.h        1.5    7/21/92
 */

#ifndef LTIERRA_H
#define LTIERRA_H

#include "license.h"
#include "configur.h"
#include "portable.h"

/* Only the haploid code is left (D10). The diploid branches were
   removed in Phase 1, step 6; the last tree with them is dca9de7. */
#if PLOIDY != 1
#error "PLOIDY must be 1: the diploid code was removed (D10)"
#endif /* PLOIDY != 1 */


#include <stdio.h>
#ifndef SEEK_SET
#define SEEK_SET 0 /* Seek from beginning of file.  */
#define SEEK_CUR 1 /* Seek from current position.  */
#define SEEK_END 2 /* Seek from end of file.  */
#endif /* SEEK_SET */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#if TIME_WITH_SYS_TIME
#include <sys/time.h>
#include <time.h>
#else /* TIME_WITH_SYS_TIME */
#if HAVE_SYS_TIME_H
#include <sys/time.h>
#else /* HAVE_SYS_TIME_H */
#include <time.h>
#endif /* HAVE_SYS_TIME_H */
#endif /* TIME_WITH_SYS_TIME */

#define MAX_MONS 8
#define BITSPERBYTE 8
#define NAMBUFSIZ 80
#define TIERRALOGNAME "tierra.log"
#define NUMSPECREG 3
#define EXPTARRSIZ   80
#define NEXEPTRNCOLS  9
#define MAXEXEPTRNGAP 10
#define TISSUEDEF_INCR 10
#define TAEV_INCR 10
#define CODE_SEG_INCR 100
#define COPY_SEG_INCR 100
#define THREADID_INCR 10
#define CALVLINT_INCR 10
#define EXETAGGEN_INCR 10
#define MAXPRINTFMTSIZ 256
#define MAXGENDEFLINLEN 255
#define MAXGENDEFNAMLEN 255
#define GENDEFARRINC 10
#define MAXHOSTNAME 80

/* cell termination codes for setting tad_extrnterm */
#define REAP_LAZY               1 /* non-reproducing - LazyTol           */
#define REAP_DISTURB            2 /* disturbance                         */
#define REAP_HALT               3 /* halt of last cpu                    */
#define REAP_NON_NET_EJECT      4 /* non-net ejection                    */
#define REAP_SOUP_FULL          5 /* soup full                           */
#define REAP_MIGRATE            6 /* emigrated to another soup (Phase 7) */
#define REAP_TOURNAMENT         7 /* lost a round of the tournament (A6) */

#if defined(TIERRA)||defined(ARGTIE)||\
    defined(GENALIGN)||defined(THREADTREE)||\
    defined(PROBE)||\
    defined(SOUPUPDTRC)
#include <errno.h>
#endif /* defined(TIERRA)||defined(ARGTIE)||
          defined(GENALIGN)||defined(THREADTREE)||
          defined(PROBE)||
          defined(SOUPUPDTRC) */

#ifdef HAVE_FCNTL_H
#include <fcntl.h>
#endif /* HAVE_FCNTL_H */

#ifdef HAVE_SYS_FILE_H
#include <sys/file.h>
#endif /* HAVE_SYS_FILE_H */


#include <signal.h>

#ifdef TSysV
#ifndef sigmask
#define sigmask(n) ((unsigned int)1 << (((n) - 1) & (32 - 1)))
#endif /* sigmask */

#endif /* TSysV */

#include <sys/types.h>
#include <sys/stat.h>

#ifndef HAVE_CRYPT_H
#define _XOPEN_SOURCE
#endif /* HAVE_CRYPT_H */
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif /* HAVE_UNISTD_H */
#ifdef HAVE_CRYPT_H
#include <crypt.h>
#else /* HAVE_CRYPT_H */
#if defined(NEED_CRYPT_PROTO)
extern char *crypt (const char *key, const char *salt);
#endif /* defined(NEED_CRYPT_PROTO) */
#endif /* HAVE_CRYPT_H */

extern int getdomainname __P((char *__name, size_t __len));
extern int nice __P((int __val));

#if HAVE_SYS_WAIT_H
#include <sys/wait.h>
#endif /* HAVE_SYS_WAIT_H */

#ifdef HAVE_DIRENT_H
#include <dirent.h>
#endif /* HAVE_DIRENT_H */




#ifdef HAVE_STDARG_H
#include <stdarg.h>
#else /* HAVE_STDARG_H */
#ifndef __VARARGS_H__
#include <varargs.h>
#endif /* __VARARGS_H__ */
#endif /* HAVE_STDARG_H */

#ifdef TIEAUDIO
#include <sys/socket.h>
#endif /* TIEAUDIO */


#ifdef TIERRA
#ifdef TIEAUDIO
#include <netdb.h>
#endif /* TIEAUDIO */
#endif /* TIERRA */

#define KEYHIT() ( TC_Menu )



#if (OPSYS == BCDOS) || (OPSYS == DJGPPDOS) || (OPSYS == WIN32TIE)
#define KEYHIT() ( KeyHit() )
#endif /* (OPSYS == BCDOS) || (OPSYS == DJGPPDOS) || (OPSYS == WIN32TIE) */


#if defined(TIERRA)||defined(PROBE)||defined(ARGTIE)

#ifndef I32UONE
#define I32UONE (uint32_t) 1
#endif /* I32UONE */

/* Register arithmetic wraps modulo 2^32 (docs/semantics.md, section 2),
 * as V6.02's reference build does. The operations are done in uint32_t.
 * Converting the result back to int32_t is implementation-defined in C23;
 * GCC and Clang define it as modulo 2^32, which these asserts check. */
static_assert((int32_t)UINT32_C(0x80000000) == INT32_MIN,
    "conversion to int32_t must be modulo 2^32");
static_assert((int32_t)UINT32_C(0xffffffff) == -1,
    "conversion to int32_t must be modulo 2^32");
static inline int32_t tadd32(int32_t a, int32_t b)
{   return (int32_t)((uint32_t)a + (uint32_t)b);
}
static inline int32_t tmul32(int32_t a, int32_t b)
{   return (int32_t)((uint32_t)a * (uint32_t)b);
}
static inline int32_t tneg32(int32_t a)    /* tneg32(INT32_MIN) == INT32_MIN */
{   return (int32_t)(0u - (uint32_t)a);
}
static inline int32_t tshl32(int32_t a, int32_t n)    /* 0 <= n < 32 */
{   return (int32_t)((uint32_t)a << n);
}

#define IsBit(seed, bit) ((((uint32_t) seed) & (I32UONE << ((uint32_t) bit))) ? 1 : 0)
/* ad(A) maps an address into [0, SoupSize). For A < 0 it negates with
 * tneg32, so ad(INT32_MIN) is (SoupSize - (INT32_MIN % SoupSize)) %
 * SoupSize, as in V6.02: 23648 for a 60,000-slot soup, not the
 * mathematical 36352 (docs/semantics.md, section 2).
 * An address already in [0, SoupSize) is returned as it is, which is what
 * the division gives there, without dividing (Phase 3b, step 6). A is
 * evaluated more than once, as before: no argument has side effects. */
#define ad(A) (((A) >= 0 && (A) < SoupSize) ? (A) \
               : (A) >=0 ? ((A)%SoupSize) \
               : ((SoupSize-(tneg32(A)%SoupSize))%SoupSize))
/* TNULL: a null pointer or one of the small markers (1 = genotype on disk,
 * ...) that the genebank arrays hold in place of a pointer. V6.02 compared
 * only the low 32 bits of the pointer, so a real pointer whose low 32 bits
 * were 0-4 counted as null; this happened with the MSan allocator (Phase 3,
 * step 8c). The full width is compared now. */
#define TNULL(pData) (((uintptr_t)(pData))<((uintptr_t)5))

#endif /* defined(TIERRA)||defined(PROBE)||defined(ARGTIE) */


#if defined(TIERRA)||defined(PROBE)||defined(ARGTIE)

#define tuintrand() ((unsigned int)(tdrand()*(((double)INTU_MAX)+1.0)))
#define tintrand()  ((int)(tdrand()*(((double)INTS_MAX)+1.0)))
#ifdef RAND64BIT
#define tlrand()    ((int32_t)((((int32_t)tintrand())<<\
                    ((int32_t)((sizeof(int32_t)*CHAR_BIT)/2)))|\
                    ((uint32_t)tuintrand())))
#define tulrand()   ((uint32_t)((((uint32_t)tuintrand())<<\
                    ((uint32_t)((sizeof(uint32_t)*CHAR_BIT)/2)))|\
                    ((uint32_t)tuintrand())))
#else /* RAND64BIT */
#define tulrand()   ((uint32_t)(tdrand()*(((double)I32U_MAX)+1.0)))
#define tlrand()    ((int32_t)(tdrand()*(((double)I32S_MAX)+1.0)))
#endif /* RAND64BIT */

/* returns random 16 bit positive signed integer */
#define tirand()  ((int16_t)(tdrand()*(((double)I16S_MAX)+1.0)))

/* returns random 16 bit unsigned integer */
#define tuirand() ((uint16_t)(tdrand()*(((double)I16U_MAX)+1.0)))

/* returns random 8 bit positive signed integer */
#define tcrand()  ((int8_t)(tdrand()*(((double)I8S_MAX)+1.0)))

/* returns random 8 bit unsigned integer */
#define tucrand() ((uint8_t)(tdrand()*(((double)I8U_MAX)+1.0)))

/* mo(A, B): ad with B in place of SoupSize. */
#define mo(A,B) ((A) >=0 ? ((A)%(B)) : (((B)-(tneg32(A)%(B)))%(B)))

#endif /* defined(TIERRA)||defined(PROBE)||defined(ARGTIE) */

#ifdef TIERRA
#define PLN_STATS 1
#define SIZ_HIST 2
#define SIZM_HIST 3
#define GEN_HIST 4
#define SIZ_QUERY 5
#define SIZ_EFF 6
#define GEN_EFF 7
#define SCRN_DEBUG 8

/* histogram sort order */
#define FREQ_SIZE 0  /* frequency/size */
#define SIZE_FREQ 1  /* size/frequency */
#define FREQ_GEN  2  /* frequency/genotype */
#define GEN_FREQ  3  /* genotype/frequency */

#endif /* TIERRA */


#ifdef TIERRA
#define WRITE 1
#define NOWRITE 0
#define EXIT 1
#define NOEXIT 0
#endif /* TIERRA */

#ifdef TIERRA
#endif /* TIERRA */

#if defined(TIERRA)||defined(ARGTIE)||\
    defined(GENALIGN)||defined(THREADTREE)||\
    defined(PROBE)||defined(SOUPUPDTRC)

typedef unsigned char Inst;
typedef Inst Instruction;
/* A genome in the genebank (.gen) is one byte per instruction. */
static_assert(sizeof(Instruction) == 1, "Instruction must be one byte");
typedef int8_t GenBits;

/*
 * contiguous genome offsets with identical sets of associated threads
 * are grouped in the same interval
 * non-contiguous genome offsets or contiguous genome offsets with different
 * sets of associated threads are grouped in different intervals
 */
typedef struct
{   int32_t oftd_start;   /* interval start  */
    int32_t oftd_end;     /* interval end    */
    int32_t oftd_thrd;    /* thread id       */
    int32_t oftd_devstat; /* 0 - nonpromoted */
                       /* 1 - promoted    */
} ofst_thd;

typedef struct {
    int32_t tsdf_tsdfstrt; /* ofst_thd array index of tissue */
                        /*    definition start            */
    int32_t tsdf_tsdfcnt[2];  /* number of ofst_thd elements in */
                           /*    tissue definition           */
                           /* 0 - nonpromoted */
                           /* 1 - promoted    */
} TissueDef;

typedef struct {
    int32_t thdi_thrd;
    int32_t thdi_thdtistrt;
    int32_t thdi_thdticnt[2];
} ThdTis;

typedef Instruction Fp FpInst;
typedef GenBits Fp FpGenB;

#endif /* defined(TIERRA)||defined(ARGTIE)||
          defined(GENALIGN)||defined(THREADTREE)||
          defined(PROBE)||defined(SOUPUPDTRC) */

#ifdef TIERRA
typedef Instruction Hp HpInst;
typedef Instruction Np NpInst;
typedef Inst Fp FpIns;
typedef struct cell TCell;
typedef struct cell Fp Pcells;
#endif /* TIERRA */

#if defined(TIERRA)||defined(ARGTIE)||\
    defined(GENALIGN)||defined(THREADTREE)||\
    defined(PROBE)||defined(SOUPUPDTRC)
typedef struct g_list GList;
typedef struct g_list Fp Pgl;
#endif /* defined(TIERRA)||defined(ARGTIE)||
          defined(GENALIGN)||defined(THREADTREE)||
          defined(PROBE)||defined(SOUPUPDTRC) */

#ifdef TIERRA
typedef int32_t Reg;   /* type for use in CPU registers */
typedef Reg *Preg;  /* pointer to register */
typedef struct
{   int32_t n;     /* allocated size of file list */
    int32_t *l;    /* pointer to list of .tmp file names */
} TmpList;      /* list of names of .tmp files in genebank */
#endif /* TIERRA */

#if defined(TIERRA)||defined(ARGTIE)||\
    defined(GENALIGN)||defined(THREADTREE)||\
    defined(PROBE)||defined(SOUPUPDTRC)
typedef struct
{   int32_t size;     /* size class (~species) */
    int8_t label[4];  /* genotype label */
} Genotype;
#endif /* defined(TIERRA)||defined(ARGTIE)||
          defined(GENALIGN)||defined(THREADTREE)||
          defined(PROBE)||defined(SOUPUPDTRC) */

#ifdef TIERRA
typedef struct
{   int32_t si;    /* size index */
    int32_t gi;    /* genotype index */
} GlIndex;
#endif /* TIERRA */

#if defined(TIERRA)||defined(ARGTIE)||\
    defined(GENALIGN)||defined(THREADTREE)||\
    defined(PROBE)||\
    defined(SOUPUPDTRC)

#include "xdr_codec.h"  /* XDR stream and the genebank structures */

#endif /* defined(TIERRA)||defined(ARGTIE)||
          defined(GENALIGN)||defined(THREADTREE)||
          defined(PROBE)||
          defined(SOUPUPDTRC) */

#if defined(TIERRA)||defined(ARGTIE)||\
    defined(GENALIGN)||defined(THREADTREE)||\
    defined(PROBE)||\
    defined(SOUPUPDTRC)

typedef struct
{   void          *dyna_array;    /* structure array   */
    DynArrCtrl     dyna_ctrl;     /* control structure */
} DynArr;

/* list structures */
typedef struct ListNode ListNode;
struct ListNode
{   ListNode *lnd_next;
    ListNode *lnd_prev;
};

typedef struct
{   ListNode *lsh_first;
    ListNode *lsh_firstlast;
    ListNode *lsh_last;
} ListHead;

#endif /* defined(TIERRA)||defined(ARGTIE)||
          defined(GENALIGN)||defined(THREADTREE)||
          defined(PROBE)||
          defined(SOUPUPDTRC) */

#if defined(TIERRA)||defined(PROBE)||defined(ARGTIE)
typedef struct
{   ofst_thd      *ofta_ofstthd;  /* structure array   */
    DynArrCtrl     ofta_ctrl;     /* control structure */
} OfstThdArr;

typedef struct
{   TissueDef     *tsda_tisdef;   /* structure array   */
    DynArrCtrl     tsda_ctrl;     /* control structure */
} TissueDefArr;

typedef struct
{   TissueDefArr bdy_tisdefar;   /* tissue definitions */
    int32_t         bdy_splttiscnt; /* split tissue count */
} BodyDef;

typedef struct
{   ThdTis        *thda_thdtis;   /* structure array   */
    DynArrCtrl     thda_ctrl;     /* control structure */
} ThdTisArr;

typedef struct /* "tissue type" lookup table - indexed by thread id */
{   int32_t          *ttta_thdtsty;  /* structure array   */
    DynArrCtrl     ttta_ctrl;     /* control structure */
} ThdTsTyArr;
#endif /* defined(TIERRA)||defined(PROBE)||defined(ARGTIE) */

#if defined(TIERRA)||defined(ARGTIE)||\
    defined(GENALIGN)||defined(THREADTREE)||\
    defined(PROBE)||defined(SOUPUPDTRC)

typedef struct /* segment data indexed by offset */
{   ThrdAnaEvent  **taea_event;  /* structure array   */
    DynArrCtrl      taea_ctrl;   /* control structure */
} ThrdAnaEventArr;

typedef struct /* segment data indexed by offset */
{   SoupUpdEvent  **suea_event;  /* structure array   */
    DynArrCtrl      suea_ctrl;   /* control structure */
} SoupUpdEventArr;

#endif /* defined(TIERRA)||defined(ARGTIE)||
          defined(GENALIGN)||defined(THREADTREE)||
          defined(PROBE)||defined(SOUPUPDTRC) */

#ifdef TIERRA
typedef struct /* structure for indexing cells in the cells arrays */
{   uint32_t a; /* which array */
    uint32_t i; /* which element of the array */
} CellInd;

#ifdef EXEINSTSIZTIMSLC
#define INSTEXECD 0 /* instruction executed */
typedef uint8_t CellGenBits;
#endif /* EXEINSTSIZTIMSLC */

typedef struct /* structure for demographic data */
{   Genotype gen; /* size and genotype name of cell */
    int32_t RanID;   /* random ID # of for this cell */
    int32_t gi;      /* index to this genotype in the gl array */
    int32_t hash;    /* hash value for this genotype */
    Mem  mg;        /* main cell genetic memory */
    int32_t fecundity; /* count of number of daughter cells produced */
    int32_t sensattempt; /* count of number of sensory system attempts */
    int32_t flags;     /* count of flags (error conditions) set */
    int32_t mov_daught; /* count of number of instructions moved to daughter */
    int32_t MovOffMin; /* minimun offset into daughter movii-ed to */
    int32_t MovOffMax; /* maximum offset into daughter movii-ed to */
    int32_t inst;   /* count of instructions executed */
    int32_t repinst;   /* count of instructions executed in each reproduction */
    int32_t instP;   /* count of parallel instructions executed */
    int32_t mut;    /* 0 = no somatic mutations, >= 1 = somatic mutations */
    int32_t flaw;   /* 0 = no flaws, >= 1 = flaws */
    int32_t max_cpus; /* max number CPUs simultaneously used during lifetime */
    Metabolism d1; /* metabolic data for first daughter */
    Genotype parent; /* size and genotype name of parent */
    CellInd ne;      /* address of daughter cell */
    int8_t is;      /* 1 = this cpu is active, in the slicer; 0 = not active */
    int8_t dm;          /* 0 = mother, 1 = daughter */
    int8_t ploidy;      /* how many tracks */
    FpInst genome;   /* pointer to genome itself, in soup */
    int32_t   origgi;   /* original cell genotype */
    int32_t nonslfmut;  /* "non-self" mutated */
    int32_t srctrksw;  /* source track has switched */
    int32_t thrdanacolldone; /* thread analysis data collection done */
    int32_t birthtime; /* time of birth */
#ifdef EXEINSTSIZTIMSLC
    CellGenBits *cellgenbits;
    int32_t ExeSegSiz; /* total executed segments */
    int32_t PExeSegSiz; /* total executed segments in parent */
#endif /* EXEINSTSIZTIMSLC */
} Dem;

typedef struct /* pointers to this, previous and next cells in queues */
{   CellInd htis;   /* index of this cell */
    CellInd n_time; /* index to next cell in slicer queue */
    CellInd p_time; /* index to previous cell in slicer queue */
    CellInd n_reap; /* index to next cell in reaper queue */
    CellInd p_reap; /* index to previous cell in reaper queue */
    CellInd h_fecu; /* index to next higher cell in fecundity queue */
    CellInd l_fecu; /* index to next  lower cell in fecundity queue */
} Que;

#ifdef IO

typedef struct
{   Preg pgbf_buf; /* put-get buffer pointer */
    int32_t pgbf_siz; /* currently allocated size of buffer */
} PGbf;

typedef struct /* structure for put-get communications */
{   PGbf pgb_put; /* "put" buffer */
    PGbf pgb_get; /* "get" buffer */
} PGb;

typedef struct /* structure for global communications */
{   int32_t gb; /* global buffer for inter-cpu communications */
    int8_t ty;  /* type of communication */
    int8_t np;  /* number participating so far */
} GloCom;

#endif /* IO */

typedef struct /* structure for communications data */
{   int32_t len; /* length of message */
    int8_t *d;   /* array for data communications */
} ComData;

typedef struct /* structure for IO for communication */
{   int32_t t;    /* tag for type of message 0 reserved for free struct */
    ComData d; /* data */
} IOS;

typedef struct /* structure for IO for communications buffer */
{
    int32_t siz; /* currently allocated size of IOS buffer */
    int32_t nio; /* index of next free IOS for incoming messages */
    IOS *io;  /* pointer to IOS buffer; 0 struct for outgoing */
} IOb;        /* 1 to (siz - 1) for incoming */
#endif /* TIERRA */

#if defined(TIERRA)||defined(ARGTIE)||\
    defined(GENALIGN)||defined(THREADTREE)||\
    defined(PROBE)||defined(SOUPUPDTRC)

typedef struct
{   int8_t n;  /* number of register to toggle */
    int8_t *r; /* list of n registers to toggle */
} Rtog;     /* for keeping track of toggled registers */

typedef struct /* there will be only one global copy of this structure */
{   Rtog Se; /* list of segment registers */
    Rtog De; /* list of destination registers */
    Rtog So; /* list of source registers */
} IDRegs;

typedef struct
{   unsigned Se:1;  /* Offset Segment F -> O */
    unsigned B:1;   /* Bits */
    unsigned De:1;  /* Destination T -> D */
    unsigned So:1;  /* Source      G -> S */
    unsigned D:1;   /* Direction   D -> I */
    unsigned H:1;   /* sHadow registers */
    unsigned P:1;   /* reverse Polish */
    unsigned C:1;   /* speCial */
    unsigned N:1;   /* sham of an experiment instruction (experiment.c) */
} IDflags;

/* The mnemonics that the simulator compares at run time, as numbers
 * (Phase 3b, step 4). GetAMap sets InstDef.mnid from the mnemonic
 * (MnLookup, genio.c); every other mnemonic is MN_OTHER. */
enum MnId : int16_t
{   MN_OTHER = 0,
    MN_call,
    MN_csync,
    MN_divide,
    MN_get,
    MN_getipp,
    MN_getippf,
    MN_halt,
    MN_ifgrtr,
    MN_imal,
    MN_mal,
    MN_movdi4,
    MN_nop0,
    MN_nop1,
    MN_offAACD,
    MN_offBBCD,
    MN_omal,
    MN_ret,
    MN_split,
    MN_surf,
    MN_surff,
    MN_movix,       /* experiment instructions (s1a.c) */
    MN_rndD,
    MN_nnx,         /* S1a (s1nn.c) */
    MN_inp,         /* world W instructions (world.c) */
    MN_out,
    MN_join,        /* ecology E instructions (ecology.c) */
    MN_divc,
    MN_lay,
    MN_take,
    MN_try,
    MN_COUNT
};

typedef struct /* structure for instruction set definitions */
{   int8_t op;                     /* op code */
    int32_t cyc;                   /* the cost in cpu cycles of this instruct */
    int8_t mn[9];                  /* assembler mnemonic */
    void (*execute) (void); /* pointer to execute function */
    void (*decode) (void);  /* pointer to decode function */
    int8_t re[8];                  /* register assignments */
    IDflags idf;                /* flags usage */
    enum MnId mnid;             /* the mnemonic as a number (Phase 3b) */
} InstDef;
#endif /* defined(TIERRA)||defined(ARGTIE)||
          defined(GENALIGN)||defined(THREADTREE)||
          defined(PROBE)||defined(SOUPUPDTRC) */

#ifdef TIERRA
typedef struct
{   unsigned E:1;    /* Error : 1 = error condition has occurred
                   0 = no error condition occurred */
    unsigned S:1;    /* Sign : resulting sign of arithmetic operation,
                   0 = +, 1 = - */
    unsigned Z:1;    /* Zero : result of arithmetic or compare operation,
                   0 = nonzero, 1 = zero */
    unsigned B:2;    /* Bits: 00 = 32, 01 = 16, 10 = 8 */
    unsigned D:1;    /* Direction: for shift, rotate, move, search */
} Flags;

typedef struct
{   int8_t i; /* index into Cpu.re array of registers */
    int8_t t; /* index into Rtog.r list of registers */
} TRind;                          /* register toggle indexes */
    /* note that TRind.t will be toggled by incrementing it with the
       modulus Rtog.n, after each toggle, TRind.i will be updated to
       provide a more direct reference to the actual Cpu.re register */

typedef struct
{   TRind Se;   /* current segment register */
    TRind De;   /* current destination register */
    TRind So;   /* current  source register */
} CRflags;      /* CPU register flags */

typedef struct
{   int8_t siz;    /* current allocated size of this buffer */
    int8_t *sig;   /* signal buffer */
} TSignal;      /* Signal buffer for cell */

typedef struct
{   int32_t ncpu; /* number of CPUs in this sync group */
    int32_t sync; /* 0 = sync not started, !0 = count remaining unsynced CPUs */
} Sync;        /* synchronization group structure */

typedef struct
{   int32_t n;   /* allocated size of sync group array */
    Sync *sy; /* sync group array */
} SyncA;      /* sync group array structure */

typedef struct
{   int32_t G;    /* sync group #, -1 = no group */
    int8_t  sync; /* wait for sync */
} CSync;       /* CPU sync structure */
/* Structures for new soup allocator. CJS, July 1992. */

typedef struct /* Describes a free area of the soup */
{  int32_t l,     /* Index of left son in cartesian tree; 
                   or index of 1st recycled node (>0);
                   or -(number of untouched nodes)   */
        r,      /* Index of rt son in cartesian tree */
        p,      /* Soup addr of this unoccupied area */
        s;      /* Size of the area (in instr slots) */
} MemFr;

typedef MemFr Fp Pmf;
#endif /* TIERRA */

#if defined(TIERRA)||defined(ARGTIE)||\
    defined(GENALIGN)||defined(THREADTREE)||\
    defined(PROBE)||defined(SOUPUPDTRC)

typedef struct      /* gene definition  */
{   int8_t *gdf_name;  /* name             */
    int32_t gdf_start; /* start            */
    int32_t gdf_end;   /* end              */
    int32_t gdf_typ;   /* type             */
                    /*    0 - ordinary  */
                    /*    1 - dev       */
    int8_t *gdf_cmnt;  /* comment          */
#ifdef GENALIGN
    int32_t gdf_cnt;   /* name usage count */
#endif /* GENALIGN */
} GenDef;

typedef struct
{   GenDef        *gdf_array;    /* indexed by order of occurrence */
    DynArrCtrl     gdf_ctrl;     /* control structure */
} GeneDefArr;
#endif /* defined(TIERRA)||defined(ARGTIE)||
          defined(GENALIGN)||defined(THREADTREE)||
          defined(PROBE)||defined(SOUPUPDTRC) */

#ifdef TIERRA
/* definitions of bits in struct g_list:
   bit  0  permanent genotype name, saved in .gen file
   bit  1  gen is saved to disk, but went extinct, then reappeared,
   and has not yet re-crossed save threshold
   bit  2  EXs = executes own instructions (self)
   bit  3  EXd = executes daughter's instructions
   bit  4  EXo = executes other cell's instructions
   bit  5  EXf = executes instructions in free memory
   bit  6  EXh = own instructions are executed by other creature (host)
   bit  7  TCs = matches template complement of self
   bit  8  TCd = matches template complement of daughter
   bit  9  TCo = matches template complement of other
   bit 10  TCf = matches template complement of free memory
   bit 11  TCh = own template complement is matched by other creature (host)
   bit 12  TPs = uses template pattern of self
   bit 13  TPd = uses template pattern of daughter
   bit 14  TPo = uses template pattern of other
   bit 15  TPf = uses template pattern of free memory
   bit 16  TPh = own template pattern is used by other creature (host)
   bit 17  MFs = moves instruction from self
   bit 18  MFd = moves instruction from daughter
   bit 19  MFo = moves instruction from other cell
   bit 20  MFf = moves instruction from free memory
   bit 21  MFh = own instructions are moved by other creature (host)
   bit 22  MTs = moves instruction to self
   bit 23  MTd = moves instruction to daughter
   bit 24  MTo = moves instruction to other cell
   bit 25  MTf = moves instruction to free memory
   bit 26  MTh = is written on by another creature (host)
   bit 27  MBs = executing other creatures code, moves inst from self
   bit 28  MBd = executing other creatures code, moves inst from daughter
   bit 29  MBo = executing other creatures code, moves inst from other cell
   bit 30  MBf = executing other creatures code, moves inst from free memory
   bit 31  MBh = other creature uses another cpu to move your instructions
 */

typedef struct /* structure for size list */
{   int32_t num_c; /* # adult creatures of this size in soup */
    int32_t num_g; /* # genotypes of this size extant in soup */
    int32_t a_num; /* allocated size of *g array */
    GList **g;  /* array of GList structures */
    int32_t *hash; /* hash array */
    double AvgRpdEff[2]; /* size class average reproduction efficiency */
                         /* (instructions executed / bytes copied */
    int32_t AvgEffCnt[2];   /* count of genotypes included in average */
                         /* reproduction efficiency */
    double sucsiznslrat; /* succ divide frac, prev million */


    int16_t *genelkup;  /* gene lookup table */
    GeneDefArr slst_gendef;
} SList;

typedef struct
{   uint32_t size;
    int32_t lbl;
    int32_t count;
    double dblcount;
    uint8_t nstar;
} HistType;

typedef struct /* record of last data output to disk */
{   int32_t time;  /* elapsed time */
    int32_t mtime; /* millions of instructions */
    int8_t bd;     /* b = birth, d = death */
    int32_t size;  /* size of creature */
    int8_t label[4]; /* genotype name of creature, e.g., aaa */
} LastOut;

#ifdef MEM_PROF

typedef struct
{   int32_t label; /* arbitrary label for this kind of allocation */
    int32_t num;   /* current number of allocations of this type */
    int32_t siz;   /* amount of memory held in allocations of this type, bytes */
} MemProf;

typedef struct
{   int32_t DynMemUse;  /* total dynamic memory allocated */
    int32_t TotNumAloc; /* total number of dynamic memory blocks allocated */
    int32_t AlocSiz;    /* current allocated size of MemProf array */
    MemProf *mpa;    /* pointer to MemProf array */
} MemProfStat;
#endif /* MEM_PROF */


#ifndef MON

typedef struct /* Multiple Monitor Socket */
{   int32_t fd;   /* File descriptor */
    int8_t flg;   /* Flag for if this socket is used(=T) or unused(=F) */
} MonSock;

#endif /* MON */




typedef struct
{   Pcells MicroSlice;   /* cell that is selected */
    int32_t MicroCpuI;      /* selected thread */
#ifdef MICRO
    int32_t TrapType;       /* trap type */
    int32_t BrkSet;         /* "break point set" flag */
    int32_t BrkFnd;         /* "break point found" flag */
    int8_t szclsgn;         /* size class or genotype */
    GlIndex prim_genome; /* primary genome */
    int32_t sizecls;        /* size class */
    GlIndex host_genome; /* host genome */
    int32_t genoffset;      /* genome offset */
    Event AbsTime;       /* absolute stop time. */
    Event IntervalTime;  /* interval stop time. */
    double pctchg;       /* percent change */
    int32_t lowlim;         /* lower boundary of limit */
    int32_t hilim;          /* upper boundary of limit */
    int8_t permtemp[2];     /* p-permanent, t-temporary, b-both */
    double avgpoprng;    /* average population over range. */
    int32_t trkcurthrd;     /* 1 = track current thread */
#endif /* MICRO */
} BrkTrapDat;

typedef struct
{   int32_t NewCpuI;
    BrkTrapDat curbrkdat;
    BrkTrapDat savbrkdat;
} BrkTrapCond;
#ifdef MICRO

#define VIEWSOUPHDRLINES                 3

#define BRKTYP_GIVENGEN_OFFSET           1
#define BRKTYP_CURCELL_OFFSET            2
#define BRKTYP_ABSTIMEINST               3
#define BRKTYP_INTRVLTIMEINST            4
#define BRKTYP_GIVENPARAGIVENHOST        5
#define BRKTYP_PCTCHGPOP                 6
#define BRKTYP_ANYPARAANYHOSTTIME        7
#define BRKTYP_ANYGENGIVENTIME           8
#define BRKTYP_GIVENPARAANYHOST          9
#define BRKTYP_ANYPARAGIVENHOST         10
#define BRKTYP_ANYGENSIZERANGE          11
#define BRKTYP_ANYPARA_HOSTSIZERANGE    12
#define BRKTYP_ANYHOST_PARASIZERANGE    13
#define BRKTYP_THRDANADATRDY            14

#endif /* MICRO */

typedef struct
{   int32_t count;
    int32_t lbl;
    int32_t moves;
    int32_t flags;
    uint32_t bits;
} size_buf;
#endif /* TIERRA */

#ifdef TIERRA
typedef struct
{   int8_t type;
    int8_t *s;
    uint32_t h;
    int32_t i;
    float f;
    double d;
    int8_t name[40];
    int8_t value[40];
} VarQuer;
#endif /* TIERRA */


#if defined(TIERRA)||defined(ARGTIE)||\
    defined(GENALIGN)||defined(THREADTREE)||\
    defined(PROBE)||defined(SOUPUPDTRC)

typedef struct CallLvlIntrv CallLvlIntrv;
struct CallLvlIntrv /* call level interval structure */
{   ListNode      clv_listnode;       /* link to list at this level */
    ListHead      clv_subintrv;       /* subordinate intervals */
    CallLvlIntrv *clv_parent;         /* parent call level interval */
    BaseCallLvlIntrv clv_base;        /* base call level interval struct */
};
#endif /* defined(TIERRA)||defined(ARGTIE)||
          defined(GENALIGN)||defined(THREADTREE)||
          defined(PROBE)||defined(SOUPUPDTRC) */

#ifdef TIERRA
typedef struct  /* struct for passing arguments from decode to execute */
{   Preg sreg;  /* pointer to source register */
    FpIns sins; /* pointer to source instruction */
    int32_t sval;  /* source value */
    int8_t stra;   /* source track */

    Preg dreg;  /* pointer to destination register */
    int32_t dval;  /* original destination value */
    FpIns dins; /* pointer to destination instruction */
    int8_t dtra;   /* destination track */
    int32_t dmod;  /* destination modulused positive this size */
    int32_t dran;  /* destination kept in signed range of this value */
    Pcells dcel; /* destination cell */

    Preg sreg2; /* pointer to 2nd source register */
    FpIns sins2;/* pointer to 2nd source instruction */
    int32_t sval2; /* 2nd source value */
    int8_t stra2;  /* 2nd source track */

    Preg dreg2; /* pointer to 2nd destination register */
    int32_t dval2; /* original destination value */
    FpIns dins2;/* pointer to 2nd destination instruction */
    int8_t dtra2;  /* 2nd destination track */
    int32_t dmod2; /* 2nd dest modulused positive this size */
    int32_t dran2; /* 2nd dest kept in signed range of this value */

    Preg sreg3; /* pointer to 3rd source register */
    FpIns sins3;/* pointer to source instruction */
    int32_t sval3; /* 3rd source value */
    int8_t stra3;  /* 3rd source track */

    Preg dreg3; /* pointer to 3rd destination register */
    int32_t dval3; /* original destination value */
    FpIns dins3;/* pointer to 3rd destination instruction */
    int8_t dtra3;  /* 3rd destination track */
    int32_t dmod3; /* 3rd dest modulused positive this size */
    int32_t dran3; /* 3rd dest kept in signed range of this value */

    Preg sreg4; /* pointer to 4th source register */
    FpIns sins4;/* pointer to 4th instruction */
    int32_t sval4; /* 4th source value */
    int8_t stra4;  /* 3rd source track */

    Preg dreg4; /* pointer to 4th destination register */
    int32_t dval4; /* original destination value */
    FpIns dins4;/* pointer to 4th destination instruction */
    int8_t dtra4;  /* 4th destination track */
    int32_t dmod4; /* 4th dest modulused positive this size */
    int32_t dran4; /* 4th dest kept in signed range of this value */

    int8_t mode;   /* mode of instruction */
    int8_t mode2;  /* 2nd mode of instruction */
    int8_t mode3;  /* 3rd mode of instruction */

    int8_t expr;   /* execute protection 0 = no protection, 1 = protected */
    int32_t oip;   /* address of instruction being executed: ce->c.ip */
    int32_t cipofst; /* ip offset relative to currently executing cell */

    uint8_t hipofsttype; /* type of host */
                     /* 0 - own memory */
                     /* 1 - own daughter */
                     /* 2 - host memory */
                     /* 3 - host daughter */
                     /* 4 - free */
    int32_t hipofst; /* ip offset relative to host */
    int32_t oncpu; /* number of allocated cpus */
    int32_t oac;   /* number of this active cpu */
    int32_t othreadid; /* currently executing thread id */
    Dem odem; /* cell demographic data */
    Mem ocellmem;
    int32_t oextrk; /* execution track */

    uint8_t odstoffsettype; /* type of host */
                        /* 0 - own memory */
                        /* 1 - own daughter */
                        /* 2 - host memory */
                        /* 3 - host daughter */
                        /* 4 - free */
    int32_t odstoffset; /* destination offset */

    uint32_t oi32a;
    uint16_t oport;
    uint8_t  onodetype;
    int32_t divide; /* 1 - last instruction was divide */
    FpIns eins; /* pointer to instruction being executed */
    int32_t  di;   /* decoded instruction (current)  for debugging */
    int32_t pdi;   /* decoded instruction (previous) for debugging */
    int8_t iip;    /* amount to increment instruction pointer */
    int8_t dib;    /* amount to decrement instruction bank */
    int32_t ts;    /* size of time slice, used to control central loop */
    int32_t oipic1; /* first index into IPMapC list, of NumNodesC */
    int32_t oipis1; /* first index into IPMapS list, of NumNodesS */
    CallLvlIntrv *crcalvlint; /* current cpu current call interval */
} PInst;
#endif /* TIERRA */

#if defined(TIERRA)||defined(ARGTIE)||\
    defined(GENALIGN)||defined(THREADTREE)||\
    defined(PROBE)||defined(SOUPUPDTRC)

typedef struct
{   CallLvlIntrv   **clid_array; /* structure array   */
                                 /* indexed by call level interval id */
    DynArrCtrl       clid_ctrl;  /* control structure */
} CalLvlIntByIDArr;

typedef struct
{   BasInstrThrd       mith_base;
    CalLvlIntByIDArr   mith_calvlint;    /* call level interval array */
} MemInstThrd;

typedef struct
{   MemInstThrd  **mita_array;    /* structure array   */
    DynArrCtrl      mita_ctrl;     /* control structure */
} MemInstThrdArr;

typedef struct
{   MemInstThrdArr mgdt_thrd_ara; /* thread array pointer */
    BasGenThrdDat mgdt_gbdt;     /* genome byte thread data */
} MemGenThrdDatEl;

typedef MemGenThrdDatEl MemGenThrdDat;

typedef struct /* segment data indexed by offset */
{   MemGenThrdDat **mgda_segbti; /* structure array   */
    DynArrCtrl      mgda_ctrl;   /* control structure */
} MemGenThrdDatArr;

typedef struct
{   BasThreadDat  mtdt_basthrdat;
} MemThreadDat;

typedef struct                    /* indexed by thread id */
{   MemThreadDat **mtda_thdatara; /* structure array   */
    DynArrCtrl     mtda_ctrl;     /* control structure */
} MemThreadDatArr;

/*
 * Thread analysis data is accessed via the ThrdAnaDat structure.  An instance
 * of this structure exists for each adult cell.  An instance also exists for
 * each genotype listed in the ram bank.
 */
typedef struct                         /* thread analysis data           */
{   MemThreadDatArr   mtad_thdatara;   /* index by thread id             */
    MemGenThrdDatArr  mtad_cpysegbti;  /* copied seg-indexed by offset   */
    MemGenThrdDatArr  mtad_codsegbti;  /* executed seg-indexed by offset */
    ThrdAnaEventArr   mtad_event;      /* event list                     */
    SoupUpdEventArr   mtad_soupupdevt; /* soup memory update event       */
    CallLvlIntrv     *mtad_rtcalvlint; /* call level interval tree root  */
    BaseThrdAnaDat    mtad_base;       /* base thrd ana data struct      */
} MemThrdAnaDat;

struct g_list /* structure for genotype list */
{   int32_t pop;           /* current number of adults of this genotype in soup */
    int32_t origpop;       /* curr num of adults originally of this genotype */
    Genotype gen;       /* genotype of creature */
    Genotype parent;    /* genotype of parent genotype (ancestor) */
    Mem  mg;            /* cell genetic memory */
    int32_t hash;          /* hash number for genome identification */
    uint32_t bits;          /* see below */
    Metabolism d1;      /* metabolic data for first daughter */
    Metabolism d2;      /* metabolic data for second daughter */
    Event originI;      /* time of origin, in instruction time */
    int32_t originC;       /* time of first origin of genotype, in clock time */
    double MaxPropPop;   /* max. propor. of NumCells reached by this gen. */
    double MaxPropInst;  /* max. propor. of SoupSize reached by this gen. */
    int32_t  MaxPop;     /* max population reached by this gen */
    Event mpp_time;     /* most recent time of MaxPropPop update */
    int8_t ploidy;         /* how many tracks */
    FpInst genome;      /* pointer to genome itself */
    FpGenB gbits;       /* pointer to genome bit field */
    int32_t max_cpus;      /* max number CPUs simult used during lifetime */


    MemThrdAnaDat glst_thrdanadat; /* thread analysis data */    
};

#endif /* defined(TIERRA)||defined(ARGTIE)||
          defined(GENALIGN)||defined(THREADTREE)||
          defined(PROBE)||defined(SOUPUPDTRC) */

#ifdef TIERRA
typedef struct /* structure for registers of virtual cpu */
{   Reg re[ALOC_REG];         /* array of registers */
    Reg ip;                   /* instruction pointer */
    Reg sp;                   /* stack pointer */
    Reg st[STACK_SIZE];       /* stack */
    Flags fl;                 /* flags */
    CRflags cf;               /* CPU Register flags */
    CSync sy;                 /* CPU sync structure */
    int8_t slicexit;             /* this cpu exits the current slice */
    int32_t threadid;            /* thread id */
    int32_t parthrdid;           /* parent thread id */
    int16_t prvgene;             /* previous gene */
    int16_t curgene;             /* current gene */

    int32_t prvcallins;          /* 1 = previous instruction was a "call" */
    /* if previous instr was a "call" and templ compl existed */
    int32_t prvcalltcmpstr;      /* template complement start, else -1 */
    int32_t prvcalltcmplen;      /* template complement length, else 0 */

    int32_t callins;             /* 1 = current instruction is a "call" */
    /* if current instr is a "call" and templ compl exists */
    int32_t calltcmpstr;         /* template complement start, else -1 */
    int32_t calltcmplen;         /* template complement length, else 0 */

    int32_t prvretins;          /* 1 = previous instruction was a "ret" */
    int32_t retins;             /* 1 = current instruction is a "ret" */
    int32_t curcallvlcell;       /*    cell                      */
    int32_t curcallvlthrd;       /*    thread                    */
    int32_t          cpu_crcalvlid;  /* current call level interval id */
    CallLvlIntrv *cpu_crcalvlint; /* current call level interval */
} Cpu;

typedef struct /* structure for cpu array */
{   TSignal sig;    /* signal buffer for this cell */
    int32_t ib;        /* instruction bank */
    int32_t ac;        /* number of this active cpu */
    Cpu *c;         /* pointer to currently active cpu */
    int32_t n;         /* number of allocated cpus */
    Cpu *ar;        /* pointer to array of cpus */
    SyncA sy;       /* sync group array */
    InstDef *d;     /* pointer to current InstDef structure for parsing */
    IOb io;         /* IO buffer for network communications */
#ifdef IO
    PGb pg;         /* IO buffer for put - get communications */
    GloCom gc;
#endif /* IO */
    int32_t threadct; /* cell thread count */
} CpuA;

struct cell /* structure for cell of organisms */
{   Dem d;  /* fecundity and times and dates of birth and death */
    Que q;  /* pointers to previous and next cells in queues */
    Mem mm; /* main cell memory */
    Mem md; /* daughter cell memory */
    CpuA c; /* virtual cpus */
    int8_t ld; /* 0 = dead, 1 = alive */
    MemThrdAnaDat cell_thrdanadat; /* cell thread analysis data */
};          /* sizeof(struct cell) = XX */

/* core_out stores the cell arrays and the free-memory nodes as raw memory,
 * and the startup output reports these sizes. */
static_assert(sizeof(TCell) == 528, "struct cell layout changed");
static_assert(sizeof(MemFr) == 16, "MemFr layout changed");

/* type for tracking communication */
typedef enum {M_normal, M_apocalypse, M_sleep, M_mutated} MigrStatus;

#ifdef DMALLOC
   #include <dmalloc.h>
#endif /* DMALLOC */

typedef int32_t HAMMINGDIST;

#endif /* TIERRA */

#ifdef MEM_CHECKER
#include "checker_api.h"
#endif /* MEM_CHECKER */

#if defined(TIERRA)||defined(ARGTIE)||\
    defined(GENALIGN)||defined(THREADTREE)||\
    defined(PROBE)||\
    defined(SOUPUPDTRC)

typedef struct
{   int32_t pec_head_t;
    int32_t pec_indx_t;
    int32_t pec_FilThrdAnaDat;
    int32_t pec_BaseCallLvlIntrv;
    int32_t pec_IdxThreadDat;
    int32_t pec_ThrdAnaEvent;
    int32_t pec_SoupUpdEvent;
    int32_t pec_FilGenThrdDat;
    int32_t pec_FilInstrThrd;
    int32_t pec_pkthdr;
} prec_enc_size;

#endif /* defined(TIERRA)||defined(ARGTIE)||
          defined(GENALIGN)||defined(THREADTREE)||
          defined(PROBE)||
          defined(SOUPUPDTRC) */


#ifdef TIERRA
typedef uint16_t chksum;
typedef int16_t schksum;
typedef uint32_t cksacc;
#define ntohchksum ntohs
#define htonchksum htons
#define ARBLRGSPEED 30000
typedef struct
{   union
    {   chksum cksh_chksum;
        uint32_t   cksh_pad;
    } cksmhdr_u;
} cksmhdr;

#endif /* TIERRA */

#if defined(TIERRA)||defined(ARGTIE)

#define CLSIMTXDIMS  2
#define CLSIMTXROW   0
#define CLSIMTXCOL   1
#define CLSTR_INC   10

#define nmax(x,y) (((x)>(y))?(x):(y))
#define nmin(x,y) (((x)<(y))?(x):(y))

#define NSTRTISTYP 2
#define STRTISINST 0
#define STRTISGENE 1

typedef struct Clstr Clstr;
struct Clstr
{   ListNode  clstr_node;
    int32_t      clstr_leafid;
    double    clstr_mrgval;
    Clstr    *clstr_parent;
#ifdef CLSTRAVGLNK
    double       clstr_wgt;
#endif /* CLSTRAVGLNK */
    ListHead  clstr_list;
};

typedef struct
{   Clstr      **clsta_array; /* indexed by order of occurrence */
    DynArrCtrl   clsta_ctrl;  /* control structure */
} ClstrArr;

#endif /* defined(TIERRA)||defined(ARGTIE) */

#if defined(NEED_STRERROR)
   #define strerror(errnum) (sys_errlist[(errnum)])
   extern char *sys_errlist[];
#endif

#include "prototyp.h"

#endif /* LTIERRA_H */
