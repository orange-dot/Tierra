/* xdr_codec.c - local XDR codec for the genebank and thread analysis data
 *
 * See xdr_codec.h. Phase 2c of docs/modernization-plan.md (D7); this file
 * replaces libtirpc's memory streams and items, rpcgen's genebank_xdr.c and
 * tiexdrcom_xdr.c, and port_xdr.c. tools/xdr-check compares it with
 * libtirpc and the rpcgen output of the last tree that used them.
 */

#include "license.h"
#include "portable.h"
#include "xdr_codec.h"

#include <stdlib.h>
#include <string.h>
#include <limits.h>

#define TRUE 1
#define FALSE 0

/* ---- stream ---- */

void xdrmem_create(XDR *xdrs, char *addr, u_int size, enum xdr_op op)
{   xdrs->x_op = op;
    xdrs->x_ops = 0;
    xdrs->x_public = 0;
    xdrs->x_private = addr;
    xdrs->x_base = addr;
    xdrs->x_handy = size;
}

void xdr_destroy(XDR *xdrs)
{   (void)xdrs;   /* a memory stream owns nothing */
}

u_int xdr_getpos(XDR *xdrs)
{   return (u_int)(xdrs->x_private - xdrs->x_base);
}

/* One 4-byte unit, big-endian. */
static bool_t put_unit(XDR *xdrs, uint32_t v)
{   unsigned char *p;

    if (xdrs->x_handy < 4)
        return FALSE;
    xdrs->x_handy -= 4;
    p = (unsigned char *)xdrs->x_private;
    p[0] = (unsigned char)(v >> 24);
    p[1] = (unsigned char)(v >> 16);
    p[2] = (unsigned char)(v >> 8);
    p[3] = (unsigned char)v;
    xdrs->x_private += 4;
    return TRUE;
}

static bool_t get_unit(XDR *xdrs, uint32_t *v)
{   const unsigned char *p;

    if (xdrs->x_handy < 4)
        return FALSE;
    xdrs->x_handy -= 4;
    p = (const unsigned char *)xdrs->x_private;
    *v = ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
         ((uint32_t)p[2] << 8) | (uint32_t)p[3];
    xdrs->x_private += 4;
    return TRUE;
}

/* ---- items ---- */

bool_t xdr_I32u(XDR *xdrs, uint32_t *objp)
{   if (xdrs->x_op == XDR_ENCODE)
        return put_unit(xdrs, *objp);
    return get_unit(xdrs, objp);
}

bool_t xdr_I32s(XDR *xdrs, int32_t *objp)
{   uint32_t v;

    if (xdrs->x_op == XDR_ENCODE)
        return put_unit(xdrs, (uint32_t)*objp);
    if (!get_unit(xdrs, &v))
        return FALSE;
    *objp = (int32_t)v;
    return TRUE;
}

bool_t xdr_I8s(XDR *xdrs, int8_t *objp)
{   int32_t i = *objp;    /* sign-extended, as libtirpc's xdr_char */

    if (!xdr_I32s(xdrs, &i))
        return FALSE;
    *objp = (int8_t)i;
    return TRUE;
}

bool_t xdr_I8u(XDR *xdrs, uint8_t *objp)
{   uint32_t u = *objp;    /* zero-extended, as libtirpc's xdr_u_char */

    if (!xdr_I32u(xdrs, &u))
        return FALSE;
    *objp = (uint8_t)u;
    return TRUE;
}

/* uint32_t holds its value in network order, so its 4 bytes go out as they
 * are. V6.02 did the same with ntohl, xdr_u_int and htonl. */
bool_t xdr_N32u(XDR *xdrs, uint32_t *objp)
{   if (xdrs->x_handy < 4)
        return FALSE;
    xdrs->x_handy -= 4;
    if (xdrs->x_op == XDR_ENCODE)
        memcpy(xdrs->x_private, objp, 4);
    else
        memcpy(objp, xdrs->x_private, 4);
    xdrs->x_private += 4;
    return TRUE;
}

/* IEEE 754 double: the high 32 bits first, then the low 32 bits. */
bool_t xdr_double(XDR *xdrs, double *objp)
{   uint32_t w[2];
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    enum { HI = 0, LO = 1 };
#else
    enum { HI = 1, LO = 0 };
#endif

    if (xdrs->x_op == XDR_ENCODE)
    {   memcpy(w, objp, sizeof(w));
        return put_unit(xdrs, w[HI]) && put_unit(xdrs, w[LO]);
    }
    memcpy(w, objp, sizeof(w));
    if (!get_unit(xdrs, &w[HI]) || !get_unit(xdrs, &w[LO]))
    {   memcpy(objp, w, sizeof(w));   /* libtirpc stores what it read */
        return FALSE;
    }
    memcpy(objp, w, sizeof(w));
    return TRUE;
}

/* ---- counted arrays ----
 *
 * The count, then the elements. On decode, a null *val is allocated (count
 * times the element size, zeroed) unless the count is 0; a non-null *val is
 * filled in place, as libtirpc's xdr_array does. */

static bool_t array_count(XDR *xdrs, u_int *len, u_int elsize)
{   if (!xdr_I32u(xdrs, (uint32_t *)len))
        return FALSE;
    return !(UINT_MAX / elsize < *len);
}

static bool_t array_alloc(XDR *xdrs, void **val, u_int len, u_int elsize,
    bool_t *done)
{   *done = FALSE;
    if (*val == NULL && xdrs->x_op == XDR_DECODE)
    {   if (len == 0)
        {   *done = TRUE;
            return TRUE;
        }
        if ((*val = calloc(1, (size_t)len * elsize)) == NULL)
            return FALSE;
    }
    return TRUE;
}

static bool_t xdrwrd_array(XDR *xdrs, u_int *len, xdrwrd **val)
{   u_int i;
    bool_t done;

    if (!array_count(xdrs, len, sizeof(xdrwrd)))
        return FALSE;
    if (!array_alloc(xdrs, (void **)val, *len, sizeof(xdrwrd), &done))
        return FALSE;
    if (done)
        return TRUE;
    for (i = 0; i < *len; i++)
        if (!xdr_N32u(xdrs, &(*val)[i]))
            return FALSE;
    return TRUE;
}

/* ---- structures (formerly tiexdrcom.x) ---- */

bool_t xdr_DynArrCtrl(XDR *xdrs, DynArrCtrl *objp)
{   return xdr_I32s(xdrs, &objp->dync_elsize) &&
           xdr_I32s(xdrs, &objp->dync_elmused) &&
           xdr_I32s(xdrs, &objp->dync_elmaloc) &&
           xdr_I32s(xdrs, &objp->dync_indir);
}

bool_t xdr_Mem(XDR *xdrs, Mem *objp)
{   return xdr_I32s(xdrs, &objp->p) &&
           xdr_I32s(xdrs, &objp->s);
}

bool_t xdr_Event(XDR *xdrs, Event *objp)
{   return xdr_I32s(xdrs, &objp->m) &&
           xdr_I32s(xdrs, &objp->i);
}

/* ---- structures (formerly genebank.x) ---- */

bool_t xdr_head_t(XDR *xdrs, head_t *objp)
{   return xdr_I32s(xdrs, &objp->g_off) &&
           xdr_I32s(xdrs, &objp->size) &&
           xdr_I32s(xdrs, &objp->n) &&
           xdr_I32s(xdrs, &objp->n_alloc) &&
           xdr_I32s(xdrs, &objp->n_thread) &&
           xdr_double(xdrs, &objp->hdsucsiznslrat) &&
           xdr_I32s(xdrs, &objp->hdsvsiznsl) &&
           xdr_I32s(xdrs, &objp->hdsvsucsiznsl);
}

bool_t xdr_GBGenome(XDR *xdrs, GBGenome *objp)
{   return xdrwrd_array(xdrs, &objp->array.array_len, &objp->array.array_val);
}

bool_t xdr_GBGenBits(XDR *xdrs, GBGenBits *objp)
{   return xdrwrd_array(xdrs, &objp->array.array_len, &objp->array.array_val);
}

bool_t xdr_Metabolism(XDR *xdrs, Metabolism *objp)
{   return xdr_I32s(xdrs, &objp->inst) &&
           xdr_I32s(xdrs, &objp->instP) &&
           xdr_I32s(xdrs, &objp->flags) &&
           xdr_I32s(xdrs, &objp->mov_daught) &&
           xdr_I32s(xdrs, &objp->BreedTrue);
}

bool_t xdr_indx_t(XDR *xdrs, indx_t *objp)
{   int i;

    for (i = 0; i < 4; i++)
        if (!xdr_I8s(xdrs, &objp->gen[i]))
            return FALSE;
    for (i = 0; i < 4; i++)
        if (!xdr_I8s(xdrs, &objp->pgen[i]))
            return FALSE;
    return xdr_I32s(xdrs, &objp->psize) &&
           xdr_Mem(xdrs, &objp->mg) &&
           xdr_I32s(xdrs, &objp->hash) &&
           xdr_I32u(xdrs, &objp->bits) &&
           xdr_I32s(xdrs, &objp->originC) &&
           xdr_Event(xdrs, &objp->originI) &&
           xdr_Event(xdrs, &objp->mppT) &&
           xdr_I32s(xdrs, &objp->mpp) &&
           xdr_I32s(xdrs, &objp->mpi) &&
           xdr_I32s(xdrs, &objp->MaxPop) &&
           xdr_Metabolism(xdrs, &objp->d1) &&
           xdr_Metabolism(xdrs, &objp->d2) &&
           xdr_I32s(xdrs, &objp->pt) &&
           xdr_I32s(xdrs, &objp->max_cpus) &&
           xdr_I32s(xdrs, &objp->g_off);
}

bool_t xdr_GBindx_t(XDR *xdrs, GBindx_t *objp)
{   u_int i;
    bool_t done;

    if (!array_count(xdrs, &objp->array.array_len, sizeof(indx_t)))
        return FALSE;
    if (!array_alloc(xdrs, (void **)&objp->array.array_val,
            objp->array.array_len, sizeof(indx_t), &done))
        return FALSE;
    if (done)
        return TRUE;
    for (i = 0; i < objp->array.array_len; i++)
        if (!xdr_indx_t(xdrs, &objp->array.array_val[i]))
            return FALSE;
    return TRUE;
}

bool_t xdr_BaseThrdAnaDat(XDR *xdrs, BaseThrdAnaDat *objp)
{   return xdr_I32s(xdrs, &objp->btad_extrnterm) &&
           xdr_I32s(xdrs, &objp->btad_termcause) &&
           xdr_I32s(xdrs, &objp->btad_termthrdid) &&
           xdr_I32s(xdrs, &objp->btad_termInstP) &&
           xdr_I32s(xdrs, &objp->btad_FilInstrThrd_ct) &&
           xdr_I32s(xdrs, &objp->btad_CalLvlIntByID_ct) &&
           xdr_I32s(xdrs, &objp->btad_callvlintcnt);
}

bool_t xdr_FilThrdAnaDat(XDR *xdrs, FilThrdAnaDat *objp)
{   return xdr_DynArrCtrl(xdrs, &objp->ftad_thdatara_ctrl) &&
           xdr_DynArrCtrl(xdrs, &objp->ftad_cpysegbti_ctrl) &&
           xdr_DynArrCtrl(xdrs, &objp->ftad_codsegbti_ctrl) &&
           xdr_DynArrCtrl(xdrs, &objp->ftad_event_ctrl) &&
           xdr_DynArrCtrl(xdrs, &objp->ftad_soupupdevt_ctrl) &&
           xdr_I32s(xdrs, &objp->ftad_rtcalvlint) &&
           xdr_BaseThrdAnaDat(xdrs, &objp->ftad_base);
}

bool_t xdr_BaseCallLvlIntrv(XDR *xdrs, BaseCallLvlIntrv *objp)
{   return xdr_I32s(xdrs, &objp->clb_id) &&
           xdr_I32s(xdrs, &objp->clb_parentid) &&
           xdr_I32s(xdrs, &objp->clb_celcallvl) &&
           xdr_I32s(xdrs, &objp->clb_thdcallvl) &&
           xdr_I32s(xdrs, &objp->clb_entinp) &&
           xdr_I32s(xdrs, &objp->clb_enthipofsttype) &&
           xdr_I32s(xdrs, &objp->clb_enthipofst) &&
           xdr_I32s(xdrs, &objp->clb_extinp) &&
           xdr_I32s(xdrs, &objp->clb_exthipofsttype) &&
           xdr_I32s(xdrs, &objp->clb_exthipofst) &&
           xdr_I32s(xdrs, &objp->clb_prom) &&
           xdr_I32s(xdrs, &objp->clb_subintrvcnt);
}

bool_t xdr_BasThreadDat(XDR *xdrs, BasThreadDat *objp)
{   return xdr_I32s(xdrs, &objp->tdt_dght1bytcpd) &&
           xdr_I32s(xdrs, &objp->tdt_dght1instex) &&
           xdr_I32s(xdrs, &objp->tdt_dght2bytcpd) &&
           xdr_I32s(xdrs, &objp->tdt_dght2instex) &&
           xdr_I32s(xdrs, &objp->tdt_instex) &&
           xdr_I32s(xdrs, &objp->tdt_fstinstex) &&
           xdr_I32s(xdrs, &objp->tdt_fstofsttyp) &&
           xdr_I32s(xdrs, &objp->tdt_lstinstex) &&
           xdr_I32s(xdrs, &objp->tdt_lstofsttyp) &&
           xdr_I32s(xdrs, &objp->tdt_locrepl) &&
           xdr_I32s(xdrs, &objp->tdt_nlocrepl) &&
           xdr_I32s(xdrs, &objp->tdt_parent) &&
           xdr_I32u(xdrs, &objp->tdt_bits) &&
           xdr_I32s(xdrs, &objp->tdt_cpu) &&
           xdr_I32s(xdrs, &objp->tdt_termcause) &&
           xdr_I32s(xdrs, &objp->tdt_fstInstP) &&
           xdr_I32s(xdrs, &objp->tdt_lstInstP);
}

bool_t xdr_IdxThreadDat(XDR *xdrs, IdxThreadDat *objp)
{   return xdr_I32s(xdrs, &objp->xtdt_threadid) &&
           xdr_BasThreadDat(xdrs, &objp->xtdt_thrdat);
}

bool_t xdr_ThrdAnaEvent(XDR *xdrs, ThrdAnaEvent *objp)
{   return xdr_I8u(xdrs, &objp->taev_eventcode) &&
           xdr_I8u(xdrs, &objp->taev_ipoffsettype) &&
           xdr_I32u(xdrs, &objp->taev_ipoffset) &&
           xdr_I32u(xdrs, &objp->taev_thrd) &&
           xdr_I8u(xdrs, &objp->taev_dstoffsettype) &&
           xdr_I32s(xdrs, &objp->taev_dstoffset) &&
           xdr_N32u(xdrs, &objp->taev_i32a) &&
           xdr_I8u(xdrs, &objp->taev_nodetype) &&
           xdr_I8u(xdrs, &objp->taev_genetrn) &&
           xdr_I32s(xdrs, &objp->taev_instP);
}

bool_t xdr_SoupUpdEvent(XDR *xdrs, SoupUpdEvent *objp)
{   return xdr_I8u(xdrs, &objp->supd_eventcode) &&
           xdr_I8u(xdrs, &objp->supd_ipoffsettype) &&
           xdr_I8u(xdrs, &objp->supd_extrk) &&
           xdr_I32u(xdrs, &objp->supd_ipoffset) &&
           xdr_I32u(xdrs, &objp->supd_thrd) &&
           xdr_I8u(xdrs, &objp->supd_dstoffsettype) &&
           xdr_I8u(xdrs, &objp->supd_dtra) &&
           xdr_I32s(xdrs, &objp->supd_dstoffset) &&
           xdr_I8u(xdrs, &objp->supd_srcoffsettype) &&
           xdr_I8u(xdrs, &objp->supd_stra) &&
           xdr_I32s(xdrs, &objp->supd_srcoffset) &&
           xdr_I32s(xdrs, &objp->supd_instP);
}

bool_t xdr_BasGenThrdDat(XDR *xdrs, BasGenThrdDat *objp)
{   return xdr_I32s(xdrs, &objp->gdt_opcnt) &&
           xdr_I32s(xdrs, &objp->gdt_dght1opcnt) &&
           xdr_I32s(xdrs, &objp->gdt_dght2opcnt) &&
           xdr_I8s(xdrs, &objp->gdt_gbits);
}

bool_t xdr_FilGenThrdDat(XDR *xdrs, FilGenThrdDat *objp)
{   return xdr_I32s(xdrs, &objp->xgdt_bytoffst) &&
           xdr_DynArrCtrl(xdrs, &objp->xgdt_thrd_ara_ctrl) &&
           xdr_BasGenThrdDat(xdrs, &objp->xgdt_gbdt);
}

bool_t xdr_BasInstrThrd(XDR *xdrs, BasInstrThrd *objp)
{   return xdr_I32s(xdrs, &objp->ith_nonprom) &&
           xdr_I32s(xdrs, &objp->ith_prom);
}

bool_t xdr_FilInstrThrd(XDR *xdrs, FilInstrThrd *objp)
{   return xdr_I32s(xdrs, &objp->fith_threadid) &&
           xdr_BasInstrThrd(xdrs, &objp->fith_base) &&
           xdr_DynArrCtrl(xdrs, &objp->fith_calvlint_ctrl);
}
