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
 *   int32_t, uint32_t      4 bytes, big-endian
 *   int8_t, uint8_t        as a 4-byte int: int8_t sign-extended, uint8_t zero-extended;
 *                   decoding keeps the low 8 bits
 *   uint32_t (xdrwrd)   the 4 bytes as they are in memory (network order)
 *   double          IEEE 754, 8 bytes, big-endian
 *   array <>        element count (4 bytes), then the elements
 *   int8_t x[4]        4 items, no count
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
extern bool_t xdr_I8s(XDR *xdrs, int8_t *objp);
extern bool_t xdr_I8u(XDR *xdrs, uint8_t *objp);
extern bool_t xdr_I32s(XDR *xdrs, int32_t *objp);
extern bool_t xdr_I32u(XDR *xdrs, uint32_t *objp);
extern bool_t xdr_N32u(XDR *xdrs, uint32_t *objp);
extern bool_t xdr_double(XDR *xdrs, double *objp);

/* ---- structures (formerly tiexdrcom.x) ---- */

struct DynArrCtrl {
	int32_t dync_elsize;
	int32_t dync_elmused;
	int32_t dync_elmaloc;
	int32_t dync_indir;
};
typedef struct DynArrCtrl DynArrCtrl;

struct Mem {
	int32_t p;
	int32_t s;
};
typedef struct Mem Mem;

struct Event {
	int32_t m;
	int32_t i;
};
typedef struct Event Event;

/* ---- structures (formerly genebank.x) ---- */

struct head_t {
	int32_t g_off;
	int32_t size;
	int32_t n;
	int32_t n_alloc;
	int32_t n_thread;
	double hdsucsiznslrat;
	int32_t hdsvsiznsl;
	int32_t hdsvsucsiznsl;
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
	int32_t inst;
	int32_t instP;
	int32_t flags;
	int32_t mov_daught;
	int32_t BreedTrue;
};
typedef struct Metabolism Metabolism;

struct indx_t {
	int8_t gen[4];
	int8_t pgen[4];
	int32_t psize;
	Mem mg;
	int32_t hash;
	uint32_t bits;
	int32_t originC;
	Event originI;
	Event mppT;
	int32_t mpp;
	int32_t mpi;
	int32_t MaxPop;
	Metabolism d1;
	Metabolism d2;
	int32_t pt;
	int32_t max_cpus;
	int32_t g_off;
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
	int32_t btad_extrnterm;
	int32_t btad_termcause;
	int32_t btad_termthrdid;
	int32_t btad_termInstP;
	int32_t btad_FilInstrThrd_ct;
	int32_t btad_CalLvlIntByID_ct;
	int32_t btad_callvlintcnt;
};
typedef struct BaseThrdAnaDat BaseThrdAnaDat;

struct FilThrdAnaDat {
	DynArrCtrl ftad_thdatara_ctrl;
	DynArrCtrl ftad_cpysegbti_ctrl;
	DynArrCtrl ftad_codsegbti_ctrl;
	DynArrCtrl ftad_event_ctrl;
	DynArrCtrl ftad_soupupdevt_ctrl;
	int32_t ftad_rtcalvlint;
	BaseThrdAnaDat ftad_base;
};
typedef struct FilThrdAnaDat FilThrdAnaDat;

struct BaseCallLvlIntrv {
	int32_t clb_id;
	int32_t clb_parentid;
	int32_t clb_celcallvl;
	int32_t clb_thdcallvl;
	int32_t clb_entinp;
	int32_t clb_enthipofsttype;
	int32_t clb_enthipofst;
	int32_t clb_extinp;
	int32_t clb_exthipofsttype;
	int32_t clb_exthipofst;
	int32_t clb_prom;
	int32_t clb_subintrvcnt;
};
typedef struct BaseCallLvlIntrv BaseCallLvlIntrv;

struct BasThreadDat {
	int32_t tdt_dght1bytcpd;
	int32_t tdt_dght1instex;
	int32_t tdt_dght2bytcpd;
	int32_t tdt_dght2instex;
	int32_t tdt_instex;
	int32_t tdt_fstinstex;
	int32_t tdt_fstofsttyp;
	int32_t tdt_lstinstex;
	int32_t tdt_lstofsttyp;
	int32_t tdt_locrepl;
	int32_t tdt_nlocrepl;
	int32_t tdt_parent;
	uint32_t tdt_bits;
	int32_t tdt_cpu;
	int32_t tdt_termcause;
	int32_t tdt_fstInstP;
	int32_t tdt_lstInstP;
};
typedef struct BasThreadDat BasThreadDat;

struct IdxThreadDat {
	int32_t xtdt_threadid;
	BasThreadDat xtdt_thrdat;
};
typedef struct IdxThreadDat IdxThreadDat;

struct ThrdAnaEvent {
	uint8_t taev_eventcode;
	uint8_t taev_ipoffsettype;
	uint32_t taev_ipoffset;
	uint32_t taev_thrd;
	uint8_t taev_dstoffsettype;
	int32_t taev_dstoffset;
	uint32_t taev_i32a;
	uint8_t taev_nodetype;
	uint8_t taev_genetrn;
	int32_t taev_instP;
};
typedef struct ThrdAnaEvent ThrdAnaEvent;

struct SoupUpdEvent {
	uint8_t supd_eventcode;
	uint8_t supd_ipoffsettype;
	uint8_t supd_extrk;
	uint32_t supd_ipoffset;
	uint32_t supd_thrd;
	uint8_t supd_dstoffsettype;
	uint8_t supd_dtra;
	int32_t supd_dstoffset;
	uint8_t supd_srcoffsettype;
	uint8_t supd_stra;
	int32_t supd_srcoffset;
	int32_t supd_instP;
};
typedef struct SoupUpdEvent SoupUpdEvent;

struct BasGenThrdDat {
	int32_t gdt_opcnt;
	int32_t gdt_dght1opcnt;
	int32_t gdt_dght2opcnt;
	int8_t gdt_gbits;
};
typedef struct BasGenThrdDat BasGenThrdDat;

struct FilGenThrdDat {
	int32_t xgdt_bytoffst;
	DynArrCtrl xgdt_thrd_ara_ctrl;
	BasGenThrdDat xgdt_gbdt;
};
typedef struct FilGenThrdDat FilGenThrdDat;

struct BasInstrThrd {
	int32_t ith_nonprom;
	int32_t ith_prom;
};
typedef struct BasInstrThrd BasInstrThrd;

struct FilInstrThrd {
	int32_t fith_threadid;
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
