/* xdr_codec.h - local XDR codec for the genebank and thread analysis data
 *
 * Phase 2c of docs/modernization-plan.md (D7). This replaces libtirpc,
 * rpcgen and the files that rpcgen generated from genebank.x and
 * tiexdrcom.x (genebank.h, tiexdrcom.h, genebank_xdr.c, tiexdrcom_xdr.c),
 * and port_xdr.c and port_xdr.h. The encoded bytes are those of V6.02:
 * XDR (RFC 4506), big-endian, every item padded to 4 bytes.
 *
 * The structures below are the ones that rpcgen generated, field for field,
 * so their layout in memory is unchanged. The functions have the names that
 * rpcgen and libtirpc used, so their callers (the txdr_* wrappers in
 * portable.c) are unchanged. Only memory streams (xdrmem_create) exist,
 * and only XDR_ENCODE and XDR_DECODE.
 *
 * Encoding of the item types:
 *   I32s, I32u      4 bytes, big-endian
 *   I8s, I8u        as a 4-byte int: I8s sign-extended, I8u zero-extended;
 *                   decoding keeps the low 8 bits
 *   N32u (xdrwrd)   the 4 bytes as they are in memory (network order)
 *   double          IEEE 754, 8 bytes, big-endian
 *   array <>        element count (4 bytes), then the elements
 *   I8s x[4]        4 items, no count
 * A call that does not fit in the rest of the buffer returns FALSE. Items
 * before the one that did not fit are already encoded or decoded, as with
 * libtirpc.
 */

#ifndef XDR_CODEC_H
#define XDR_CODEC_H

#include "license.h"
#include "portable.h"
#include <sys/types.h>  /* u_int, caddr_t */

/* ---- stream ---- */

typedef int bool_t;

/* The declarations below are full prototypes, as rpcgen and libtirpc gave
 * them, not P_() declarations: P_() is empty unless ANSI is defined. */

enum xdr_op
{   XDR_ENCODE = 0,
    XDR_DECODE = 1
};

/* A memory stream. The fields are laid out as in libtirpc's XDR, so that
 * the functions that keep an XDR on their stack have the same frame. Only
 * x_op, x_private, x_base and x_handy are used. */
typedef struct xdr_stream
{   enum xdr_op x_op;      /* XDR_ENCODE or XDR_DECODE */
    const void *x_ops;     /* unused, always 0 */
    char *x_public;        /* unused, always 0 */
    char *x_private;       /* next byte */
    char *x_base;          /* start of the buffer */
    u_int x_handy;         /* bytes left in the buffer */
} XDR;

extern void xdrmem_create(XDR *xdrs, char *addr, u_int size,
    enum xdr_op op);
extern void xdr_destroy(XDR *xdrs);
extern u_int xdr_getpos(XDR *xdrs);

/* ---- items (formerly port_xdr.c) ---- */

#define xdr_xdrwrd xdr_N32u
extern bool_t xdr_I8s(XDR *xdrs, I8s *objp);
extern bool_t xdr_I8u(XDR *xdrs, I8u *objp);
extern bool_t xdr_I32s(XDR *xdrs, I32s *objp);
extern bool_t xdr_I32u(XDR *xdrs, I32u *objp);
extern bool_t xdr_N32u(XDR *xdrs, N32u *objp);
extern bool_t xdr_double(XDR *xdrs, double *objp);

/* ---- structures (formerly tiexdrcom.x) ---- */

struct DynArrCtrl {
	I32s dync_elsize;
	I32s dync_elmused;
	I32s dync_elmaloc;
	I32s dync_indir;
};
typedef struct DynArrCtrl DynArrCtrl;

struct Mem {
	I32s p;
	I32s s;
};
typedef struct Mem Mem;

struct Event {
	I32s m;
	I32s i;
};
typedef struct Event Event;

/* ---- structures (formerly genebank.x) ---- */

struct head_t {
	I32s g_off;
	I32s size;
	I32s n;
	I32s n_alloc;
	I32s n_thread;
	double hdsucsiznslrat;
	I32s hdsvsiznsl;
	I32s hdsvsucsiznsl;
};
typedef struct head_t head_t;

struct GBGenome {
	struct {
		u_int array_len;
		xdrwrd *array_val;
	} array;
};
typedef struct GBGenome GBGenome;

struct GBGenBits {
	struct {
		u_int array_len;
		xdrwrd *array_val;
	} array;
};
typedef struct GBGenBits GBGenBits;

struct Metabolism {
	I32s inst;
	I32s instP;
	I32s flags;
	I32s mov_daught;
	I32s BreedTrue;
};
typedef struct Metabolism Metabolism;

struct indx_t {
	I8s gen[4];
	I8s pgen[4];
	I32s psize;
	Mem mg;
	I32s hash;
	I32u bits;
	I32s originC;
	Event originI;
	Event mppT;
	I32s mpp;
	I32s mpi;
	I32s MaxPop;
	Metabolism d1;
	Metabolism d2;
	I32s pt;
	I32s max_cpus;
	I32s g_off;
};
typedef struct indx_t indx_t;

struct GBindx_t {
	struct {
		u_int array_len;
		indx_t *array_val;
	} array;
};
typedef struct GBindx_t GBindx_t;

struct BaseThrdAnaDat {
	I32s btad_extrnterm;
	I32s btad_termcause;
	I32s btad_termthrdid;
	I32s btad_termInstP;
	I32s btad_FilInstrThrd_ct;
	I32s btad_CalLvlIntByID_ct;
	I32s btad_callvlintcnt;
};
typedef struct BaseThrdAnaDat BaseThrdAnaDat;

struct FilThrdAnaDat {
	DynArrCtrl ftad_thdatara_ctrl;
	DynArrCtrl ftad_cpysegbti_ctrl;
	DynArrCtrl ftad_codsegbti_ctrl;
	DynArrCtrl ftad_event_ctrl;
	DynArrCtrl ftad_soupupdevt_ctrl;
	I32s ftad_rtcalvlint;
	BaseThrdAnaDat ftad_base;
};
typedef struct FilThrdAnaDat FilThrdAnaDat;

struct BaseCallLvlIntrv {
	I32s clb_id;
	I32s clb_parentid;
	I32s clb_celcallvl;
	I32s clb_thdcallvl;
	I32s clb_entinp;
	I32s clb_enthipofsttype;
	I32s clb_enthipofst;
	I32s clb_extinp;
	I32s clb_exthipofsttype;
	I32s clb_exthipofst;
	I32s clb_prom;
	I32s clb_subintrvcnt;
};
typedef struct BaseCallLvlIntrv BaseCallLvlIntrv;

struct BasThreadDat {
	I32s tdt_dght1bytcpd;
	I32s tdt_dght1instex;
	I32s tdt_dght2bytcpd;
	I32s tdt_dght2instex;
	I32s tdt_instex;
	I32s tdt_fstinstex;
	I32s tdt_fstofsttyp;
	I32s tdt_lstinstex;
	I32s tdt_lstofsttyp;
	I32s tdt_locrepl;
	I32s tdt_nlocrepl;
	I32s tdt_parent;
	I32u tdt_bits;
	I32s tdt_cpu;
	I32s tdt_termcause;
	I32s tdt_fstInstP;
	I32s tdt_lstInstP;
};
typedef struct BasThreadDat BasThreadDat;

struct IdxThreadDat {
	I32s xtdt_threadid;
	BasThreadDat xtdt_thrdat;
};
typedef struct IdxThreadDat IdxThreadDat;

struct ThrdAnaEvent {
	I8u taev_eventcode;
	I8u taev_ipoffsettype;
	I32u taev_ipoffset;
	I32u taev_thrd;
	I8u taev_dstoffsettype;
	I32s taev_dstoffset;
	N32u taev_i32a;
	I8u taev_nodetype;
	I8u taev_genetrn;
	I32s taev_instP;
};
typedef struct ThrdAnaEvent ThrdAnaEvent;

struct SoupUpdEvent {
	I8u supd_eventcode;
	I8u supd_ipoffsettype;
	I8u supd_extrk;
	I32u supd_ipoffset;
	I32u supd_thrd;
	I8u supd_dstoffsettype;
	I8u supd_dtra;
	I32s supd_dstoffset;
	I8u supd_srcoffsettype;
	I8u supd_stra;
	I32s supd_srcoffset;
	I32s supd_instP;
};
typedef struct SoupUpdEvent SoupUpdEvent;

struct BasGenThrdDat {
	I32s gdt_opcnt;
	I32s gdt_dght1opcnt;
	I32s gdt_dght2opcnt;
	I8s gdt_gbits;
};
typedef struct BasGenThrdDat BasGenThrdDat;

struct FilGenThrdDat {
	I32s xgdt_bytoffst;
	DynArrCtrl xgdt_thrd_ara_ctrl;
	BasGenThrdDat xgdt_gbdt;
};
typedef struct FilGenThrdDat FilGenThrdDat;

struct BasInstrThrd {
	I32s ith_nonprom;
	I32s ith_prom;
};
typedef struct BasInstrThrd BasInstrThrd;

struct FilInstrThrd {
	I32s fith_threadid;
	BasInstrThrd fith_base;
	DynArrCtrl fith_calvlint_ctrl;
};
typedef struct FilInstrThrd FilInstrThrd;

/* ---- structure functions ---- */

extern bool_t xdr_DynArrCtrl(XDR *xdrs, DynArrCtrl *objp);
extern bool_t xdr_Mem(XDR *xdrs, Mem *objp);
extern bool_t xdr_Event(XDR *xdrs, Event *objp);
extern bool_t xdr_head_t(XDR *xdrs, head_t *objp);
extern bool_t xdr_GBGenome(XDR *xdrs, GBGenome *objp);
extern bool_t xdr_GBGenBits(XDR *xdrs, GBGenBits *objp);
extern bool_t xdr_Metabolism(XDR *xdrs, Metabolism *objp);
extern bool_t xdr_indx_t(XDR *xdrs, indx_t *objp);
extern bool_t xdr_GBindx_t(XDR *xdrs, GBindx_t *objp);
extern bool_t xdr_BaseThrdAnaDat(XDR *xdrs, BaseThrdAnaDat *objp);
extern bool_t xdr_FilThrdAnaDat(XDR *xdrs, FilThrdAnaDat *objp);
extern bool_t xdr_BaseCallLvlIntrv(XDR *xdrs, BaseCallLvlIntrv *objp);
extern bool_t xdr_BasThreadDat(XDR *xdrs, BasThreadDat *objp);
extern bool_t xdr_IdxThreadDat(XDR *xdrs, IdxThreadDat *objp);
extern bool_t xdr_ThrdAnaEvent(XDR *xdrs, ThrdAnaEvent *objp);
extern bool_t xdr_SoupUpdEvent(XDR *xdrs, SoupUpdEvent *objp);
extern bool_t xdr_BasGenThrdDat(XDR *xdrs, BasGenThrdDat *objp);
extern bool_t xdr_FilGenThrdDat(XDR *xdrs, FilGenThrdDat *objp);
extern bool_t xdr_BasInstrThrd(XDR *xdrs, BasInstrThrd *objp);
extern bool_t xdr_FilInstrThrd(XDR *xdrs, FilInstrThrd *objp);

#endif /* XDR_CODEC_H */
