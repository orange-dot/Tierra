/* @(#)instruct.c       1.34 2/13/95 */
/* instruct.c 30-3-98 instruction set for the Tierra Simulator */
/* Tierra Simulator V5.0: Copyright (c) 1991 - 1998 */
/* Tom Ray & Virtual Life */
/* MemProf labels: #07XX, in use: 0700-0708 */
/* FEError labels: #07XX, in use: 0706-0707 710-714 0717-0731 */

#include "license.h"
#include "tierra.h"
#include "globals.h"


static void adrfindtmp (int32_t tmpcall);

/*
 * DoRPNd - downshift RPN register stack
 */
void DoRPNd(void)
{   int32_t i;

    if (ce->c.d->idf.P)
        for (i = 1; i < NUMREG - 1; i++)
            ce->c.c->re[i] = tadd32(ce->c.c->re[i + 1], flaw());
}

/*
 * DoRPNu - upshift RPN register stack
 */
void DoRPNu(void)
{   int32_t i;

    if (ce->c.d->idf.P)
        for (i = NUMREG - 1; i > 0; i--)
            ce->c.c->re[i] = tadd32(ce->c.c->re[i - 1], flaw());
}

/*
 * DoFlags - update cpu register flags
 */
void DoFlags(void)
{   ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
    if (*(is.dreg) == 0)
        ce->c.c->fl.Z = 1;
    if (*(is.dreg) < 0)
        ce->c.c->fl.S = 1;
}

/*
 * DoMods - subject *(is.dreg) to specified modulus if given
 *          otherwise if a range limit is given, and *(is.dreg) is outside
 *             the specified range, then zero *(is.dreg)
 *          clear modulus and range limit after use
 *
 * is.dreg - destination before modulus and range check
 * is.dmod - modulus or zero if none
 * is.dran - range limit or zero if none
 */
void DoMods(void)
{   if (is.dmod)
        *(is.dreg) = mo(*(is.dreg), is.dmod);
    else if (is.dran && (*(is.dreg) > is.dran || *(is.dreg) < -is.dran))
        *(is.dreg) = 0;
    is.dmod = is.dran = 0;
}

/*
 * DoMods2 - subject *(is.dreg) to specified modulus if given
 *          otherwise if a range limit is given, and *(is.dreg) is outside
 *             the specified range, then zero *(is.dreg)
 *          clear modulus and range limit after use
 *
 * is.dreg2 - destination before modulus and range check
 * is.dmod2 - modulus or zero if none
 * is.dran2 - range limit or zero if none
 */
void DoMods2(void)
{   if (is.dmod2)
        *(is.dreg2) = mo(*(is.dreg2), is.dmod2);
    else if (is.dran2 && (*(is.dreg2) > is.dran2 || *(is.dreg2) < -is.dran2))
        *(is.dreg2) = 0;
    is.dmod2 = is.dran2 = 0;
}

/*
 * DoMods3 - subject *(is.dreg) to specified modulus if given
 *          otherwise if a range limit is given, and *(is.dreg) is outside
 *             the specified range, then zero *(is.dreg)
 *          clear modulus and range limit after use
 *
 * is.dreg3 - destination before modulus and range check
 * is.dmod3 - modulus or zero if none
 * is.dran3 - range limit or zero if none
 */
void DoMods3(void)
{   if (is.dmod3)
        *(is.dreg3) = mo(*(is.dreg3), is.dmod3);
    else if (is.dran3 && (*(is.dreg3) > is.dran3 || *(is.dreg3) < -is.dran3))
        *(is.dreg3) = 0;
    is.dmod3 = is.dran3 = 0;
}

/*
 * nop - no operation
 * takes no arguments, returns no values
 * clears E, S, and Z cpu flags
 *
 */
void nop(void) /* no operation */
{   ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
}

#ifdef SHADOW

/* void regorder() adjust register order
 * is.sval  = the number of the register that will go to the top
 */
void regorder(void) /* adjust register order */
{   pushst();
    ce->c.c->re[NUMREG] = is.sval;
    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
}

/*
 * pushst - push shadow register stack up once
 *          called by regorder()
 */
void pushst(void)
{   int32_t i;

    for (i = (2 * NUMREG) - 1; i > NUMREG; i--)
        ce->c.c->re[i] = ce->c.c->re[i - 1];
}

#endif /* SHADOW */

/*
 * rollu - roll RPN register stack up once
 */
void rollu(void)
{   int32_t tvar;
    int32_t i;

    tvar = tadd32(ce->c.c->re[i = NUMREG - 1], flaw());
    for (; i > 0; i--)
        ce->c.c->re[i] = tadd32(ce->c.c->re[i - 1], flaw());
    ce->c.c->re[0] = tvar;
    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
}

/*
 * rolld - roll RPN register stack down once
 */
void rolld(void)
{   int32_t tvar;
    int32_t i;

    tvar = tadd32(ce->c.c->re[0], flaw());
    for (i = 0; i < NUMREG - 1; i++)
        ce->c.c->re[i] = tadd32(ce->c.c->re[i + 1], flaw());
    ce->c.c->re[NUMREG - 1] = tvar;
    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
}

/*
 * enter - RPN stack "enter" operation
 */
void enter(void)
{
    int32_t i;

    for (i = NUMREG - 1; i > 0; i--)
        ce->c.c->re[i] = tadd32(ce->c.c->re[i - 1], flaw());
    ce->c.c->re[0] = tadd32(ce->c.c->re[0], flaw());
    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
}

/*
 * exch - "execute" function for "register value exchange" instruction
 */
/* takes no arguments, returns no values (except clears flag) */
void exch(void)
{   *(is.dreg) = is.sval2;
    DoMods();
    *(is.dreg2) = is.sval;
    DoMods2();
    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
}

/* void not() *(is.dreg) = ~(is.sval) + flaw();
 * is.dreg = destination register
 * is.sval = value whose bits will be flipped and put in dest reg
 * is.dmod = value by which to modulus destination register
 * is.dran = range within which to contain destination register
 */
void not(void) /* flip all bits of destination register */
{   *(is.dreg) = tadd32(~(*(is.dreg)), flaw());
    DoMods();
    DoFlags();
}

/* void notl() *(is.dreg) = !(is.sval) + flaw();
 * is.dreg = destination register
 * is.sval = value whose logical not will be put in dest reg
 */
void notl(void) /* logical not of source value */
{   if (!flaw())
        *(is.dreg) = !(*(is.dreg));
    DoFlags();
}

/* void not0() *(is.dreg) ^= (1 + flaw());
 * is.dreg = destination register, whose bit will be flipped
 * is.dmod = value by which to modulus destination register
 * is.dran = range within which to contain destination register
 */
void not0(void) /* flip low order bit of destination register */
{   *(is.dreg) ^= (1 + flaw());
    DoMods();
    DoFlags();
}

#ifdef FUTURE

/* BEGIN GLOBAL INTER-PROCESSOR COMMUNICATIONS */

void bcs()                      /* broadcast send */
{   }

void bcr()                      /* broadcast receive */
{   }

void bsu()                      /* broadcast sum */
{   }

void togpar()                   /* toggle participation */
{   }

void gloor()                    /* global or */
{   }

void pscan()                    /* plus scan of cpus */
{   }

/* END GLOBAL INTER-PROCESSOR COMMUNICATIONS */

/* BEGIN POINT TO POINT INTER-PROCESSOR COMMUNICATIONS */

void ppsend()       /* send IOS data to specific other processor */
{   }

void ppreceive()    /* receive IOS data to specific other processor */
{   }

void setag()        /* set tag, otherwise, tag is -1 */
{   }

void setsrc()       /* set processor to receive from, -1 means any proc */
{   }

void setdst()       /* set processor to send to */
{   }

void ifsfl()        /* if send flag is set, do next inst, otherwise skip */
{   }

/* END POINT TO POINT INTER-PROCESSOR COMMUNICATIONS */

#endif /* FUTURE */

/*
 * n a m e
 *
 * copy data from IOS struct to soup
 *
 * int32_t   dest = offset into cell where data is written
 * IOS *  ios  = pointer to the IOS structure
 * int32_t * size = size of the data written, return data
 *
 * Returns: 1 on success, 0 on failure
 */
int8_t WriteIOSToSoup(Pcells cp, int32_t dest, IOS * ios, int32_t *size)
{   uint8_t *buf;
    int8_t ok = 1,svchr;
    int32_t i, tadr, nethdrlen;
    MemThrdAnaDat *memthrdanadat=&(cp->cell_thrdanadat);
    Pcells *clist;
    int32_t nclist;

    nethdrlen=8;
    /* create char buffer, copy tag, source address and data to buffer */
    /* tag = 4, source address = 16, data = len bytes */
    buf = (uint8_t *) tcalloc(nethdrlen + ios->d.len, sizeof(uint8_t), 701);
    *((Intu *) (buf + 0)) = ios->t;
    *((Ints *) (buf + 4)) = ios->d.len;
    memcpy(buf+nethdrlen, ios->d.d, ios->d.len);

    nclist=0;
    clist=NULL;
    for(i=0;i<(nethdrlen+(ios->d.len));i++)
    {   tadr = ad(dest + i);
#ifdef WRITEPROT
        if (PrivWrite(cp, tadr))
        {
#endif /* WRITEPROT */
            svchr=*((uint8_t *)(soup+tadr));
            *((uint8_t *)(soup+tadr))=*((uint8_t *)(buf+i));
            if(GeneBnker&&((*((uint8_t *)(soup+tadr)))!=svchr))
                MutBookeep(tadr,1,&clist,&nclist);
            AllocSoupUpdEvent(memthrdanadat, -1, tadr);
#ifdef WRITEPROT
        }
        else
            ok=0;
#endif /* WRITEPROT */
    }
    CellMutBookeep(clist,nclist);
    tfree(buf, (nethdrlen+ios->d.len)*sizeof(uint8_t), 701);
    *size = nethdrlen+ios->d.len;
    return ok;
}

/*
 * n a m e
 *
 * description
 *
 * Returns:
 */
void InitIOS(IOS *ios) /* initialize IOS structure */
{   ios->t = 0;


    if (ios->d.d)
        tfree(ios->d.d, ios->d.len * sizeof(int8_t), 702);
    ios->d.d = NULL;
    ios->d.len = 0;
}

/*
 * n a m e
 *
 * description
 *
 * Returns:
 */
/* copy data from soup to IOS buffer */
int8_t WriteIOS(
    Pcells cp,
    int32_t sou) /* address in soup where data will be copied from */
{   IOS *ios;
    uint8_t *buf = (uint8_t *) soup + sou;
    int32_t nethdrlen;
    int8_t rtnval=0;

    ios = GetIOSOut(cp);
    InitIOS(ios);
    /* tag = 4, source address = 16, data = 4 + len bytes */
#ifdef READPROT
    if(PrivReadRange(cp,sou,sou+3))
    {
#endif /* READPROT */
        ios->t=(int32_t)(*((Ints *)(buf)));
#ifdef READPROT
        if(PrivReadRange(cp,sou+4,sou+7))
        {
#endif /* READPROT */
        
                        ios->d.len=(int32_t)(*((Ints *)(buf+4)));
                        nethdrlen=8;
                    
#ifdef READPROT
                        if(PrivReadRange(cp,sou+nethdrlen,
                            sou+nethdrlen+ios->d.len))
                        {
#endif /* READPROT */
                            ios->d.d=(int8_t *)tcalloc(
                                ios->d.len,sizeof(int8_t),702);
                            memcpy(ios->d.d, buf+
                                nethdrlen, ios->d.len);
                            rtnval=1;
#ifdef READPROT
                        }
                    }
                }
            }
        }
    }
#endif /* READPROT */
    if(!rtnval)
        InitIOS(ios);
    return rtnval;
}

/*
 * GetIOSOut - get address of IOS output structure for given cell
 *             create if non-existent
 *
 * cp - pointer to given cell
 */
IOS *GetIOSOut(Pcells cp) /* get address of IOS output structure */
{   if (!cp->c.io.siz)  /* if no buffer, make buffer */
    {   cp->c.io.siz = 1;
        cp->c.io.io = (IOS *) tcalloc((uint32_t) 1, (uint32_t) sizeof(IOS), 700);
    }
    return cp->c.io.io;
}

/* END NETWORK COMMUNICATIONS */

#ifdef IO

/* 
 * Preg GetFreeIOBuf - find get buf reg to write incoming message to
 *
 * cp - pointer to cell to receive incoming message
 * 
 * return: pointer to message buffer
 *
 * cp->c.pg.pb[cp->c.pg.gsiz]     == index of next output value to be read
 * cp->c.pg.pb[cp->c.pg.gsiz + 1] == index of next output value to be written
 */
/* find free PGbf element */
Preg GetFreeIOBuf(PGbf *putgetbuf, int32_t maxbufsize)
{   int32_t i, npg, siz=putgetbuf->pgbf_siz;

    if (!siz)   /* if no buffer, make buffer */
    {   putgetbuf->pgbf_siz=1;
        putgetbuf->pgbf_buf=(Preg)tcalloc(3, sizeof(Reg), 703);
        return putgetbuf->pgbf_buf;
    }
    npg=(int32_t)((putgetbuf->pgbf_buf)[siz+1]);
    if(npg<siz)  /* next location is within allocated buffer */
        return &((putgetbuf->pgbf_buf)[npg]);
    if(npg>=maxbufsize)
        FEError(-706, EXIT, WRITE,
            "Tierra GetFreeIOBuf() error in npg value");
    putgetbuf->pgbf_buf=(Preg)trecalloc(
        (void *)(putgetbuf->pgbf_buf),
        (siz+3)*sizeof(Reg), (siz+2)*sizeof(Reg), 703);
    for(i=siz+2; i>siz; i--)
        (putgetbuf->pgbf_buf)[i]=(putgetbuf->pgbf_buf)[i-1];
    siz=++(putgetbuf->pgbf_siz);
    if (npg >= siz)
        FEError(-707, EXIT, WRITE,
            "Tierra GetFreeIOBuf() error 2 in npg value");
    return &((putgetbuf->pgbf_buf)[npg]);
}

/* 
 * Preg GetFreePutBuf - find put buf reg to write incoming message to
 *
 * cp - pointer to cell to receive incoming message
 *
 * return: pointer to "put" buffer
 *
 * cp->c.pg.pb[cp->c.pg.psiz]     == index of next output value to be read
 * cp->c.pg.pb[cp->c.pg.psiz + 1] == index of next output value to be written
 */
void FreePGbf(PGbf *pgbf)
{   if(pgbf->pgbf_buf)
    {   tfree((void *)(pgbf->pgbf_buf),
            (pgbf->pgbf_siz)*sizeof(Reg), 703);
        memset((char *)pgbf, 0, sizeof(PGbf));
    }
}

void SavePGbf(PGbf *pgbf, FILE *ouf)
{   if(pgbf->pgbf_buf)
        tfwrite((int8_t Fp)(pgbf->pgbf_buf),
            sizeof(Reg), (pgbf->pgbf_siz)+2, ouf);
}

void ReadPGbf(PGbf *pgbf, FILE *inf)
{   if(pgbf->pgbf_buf)
    {   (pgbf->pgbf_buf)=(Preg)
            tcalloc((pgbf->pgbf_siz)+2, sizeof(Reg), 704);
        tfread((int8_t Fp)(pgbf->pgbf_buf),
            sizeof(Reg), (pgbf->pgbf_siz)+2, inf);
    }
}

/* 
 * put - write a value to the output buffer (prayer)
 * ce->c.pg.pb[ce->c.pg.psiz]     == index of next output value to be read
 * ce->c.pg.pb[ce->c.pg.psiz + 1] == index of next output value to be written
 *
 * is.dreg = destination "register" in the put buffer
 * is.sval = value to be placed in the dest reg
 * is.dmod = value by which to modulus destination register
 * is.dran = range within which to contain destination register
 */
void put(void) /* write a value to the output buffer (prayer) */
{   if((is.dreg)==(&BitBucket))
    {   ce->c.c->fl.E = 1;
        return;
    }
    movdd();
    WritePGbfVal(&(ce->c.pg.pgb_put), MaxPutBufSiz);
    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
}

/*
 * n a m e
 *
 * description
 *
 * Returns:
 */
/* void put() write a value to the output buffer
 * ce->c.pg.pb[ce->c.pg.psiz]     == index of next output value to be read
 * ce->c.pg.pb[ce->c.pg.psiz + 1] == index of next output value to be written
 *
 * is.dcel  = destination cell, in whose buffer the value will be put
 * is.dreg  = destination "register" in the put buffer
 * is.dval3 = destination for address returned by adr()
 * is.mode3 = 0 = broadcast to other cells' get buffer
 *            1 = write to other cell's get buffer
 *
 * void adr() find address of a template
 * is.mode  = search mode: 1 = forward, 2 = backward, 0 = outward
 * is.mode2 =  preference: 1 = forward, 2 = backward, and return for
 *        direction found: 1 = forward, 2 = backward, 3 = both, 0 = none
 * is.dval  = starting address for forward search
 * is.dval2 = starting address for backward search
 * is.dreg  = destination register where target address will be stored
 * is.dreg2 = destination register where template size will be stored
 * is.dreg3 = destination register where offset of target will be stored
 * is.sval  = return address if template size = 0
 * is.sval2 = template size, 0 = no template
 * is.sval3 = search limit, and return for distance actually searched
 * is.dmod  = modulus value for is.dreg
 * is.dmod2 = modulus value for is.dreg2
 * is.dmod3 = modulus value for is.dreg3
 */
void puticc(void) /* write a value to the output buffer */
{   Pcells dc = is.dcel;
    int32_t ta, lpl = Put_limit;
    int8_t tmode2 = is.mode2;

    if (is.dreg == &BitBucket)
    {   ce->c.c->fl.E = 1;
        return;
    }
    if (is.mode3)  /* write to other cell's get buffer */
        Write2Get(dc, is.sval);
    else
    {   adr();
        if (!ce->c.c->fl.E)
            do  /* broadcast to other cells' get buffer */
            {   if (is.mode2 == 1 || is.mode2 == 3)
                {   ta = is.dval - 1;
                    if ( (is.dcel = FindPutCell(ce, ad(ta)))!=0 )
                    {   Write2Get(is.dcel, is.sval);
                    }
                }
                if (is.mode2 == 2 || is.mode2 == 3)
                {   ta = is.dval2 - 1;
                    if ( (is.dcel = FindPutCell(ce, ad(ta)))!=0 )
                    {   Write2Get(is.dcel, is.sval);
                    }
                }
                is.mode2 = tmode2;
                lpl -= is.sval3;
                is.sval3 = lpl;
                is.dval++;
                is.dval2--;
                adr();
            }
            while (!ce->c.c->fl.E);
    }
    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
}

/*
 * FindPutCell - find destination cell at given address for "put" message
 *
 * cp - pointer to cell with same execution track
 * adre - given address
 *
 * return - pointer to structure of cell at given address
 *
 */
Pcells FindPutCell(Pcells cp, int32_t adre)
{   Pcells lcp;
    int8_t md;

    if ((id[soup[adre%InstNum]].mnid != MN_get)
        || adre < 0 || adre >= SoupSize || IsFree(adre))
        lcp = NULL;
    else
        WhichCell(adre, &lcp, &md);
    return lcp;
}

/*
 * ReadFPut - for god to read the data in the output buffer
 *
 * cp - pointer to cell with message to be read from the output buffer
 *
 * return: *value - value from output buffer
 *         0-failure, 1=success
 *
 * cp->c.pg.pb[cp->c.pg.psiz]     == index of next output value to be read
 * cp->c.pg.pb[cp->c.pg.psiz + 1] == index of next output value to be written
 *
 */
/* for god to read the data in the output buffer */
int8_t ReadFPut(Pcells cp, int32_t *value)
{   return ReadPGbfVal(&(cp->c.pg.pgb_put), value);
}

int8_t ReadPGbfVal(PGbf *putgetbuf, int32_t *value)
{   Preg pgbf_buf=putgetbuf->pgbf_buf;
    int32_t pgbf_siz=putgetbuf->pgbf_siz;
    int32_t wi, ri;

    ri=pgbf_siz;
    wi=ri+1;
    if(!pgbf_siz)    /* there is no buffer */
        return 0;
    if(pgbf_buf[ri]==pgbf_buf[wi])
        return 0;
    (*value)=pgbf_buf[pgbf_buf[ri]];
    pgbf_buf[ri]=(pgbf_buf[ri]+1)%pgbf_siz;
    return 1;
}

void WritePGbfVal(PGbf *putgetbuf, int32_t maxpgbufsize)
{   Preg pgbf_buf=putgetbuf->pgbf_buf;
    int32_t pgbf_siz=putgetbuf->pgbf_siz;
    int32_t wi, ri;

    ri=pgbf_siz;
    wi=ri+1;
    if((pgbf_siz>1)&&(pgbf_buf[wi]==pgbf_buf[ri]))
        (pgbf_buf)[ri]=(pgbf_buf[ri]+1)%maxpgbufsize;
    pgbf_buf[wi]=(pgbf_buf[wi]+1)%maxpgbufsize;
}

/*
 * n a m e
 *
 * description
 *
 * Returns:
 */
/* void get() read a value from the input buffer
 * ce->c.pg.gb[ce->c.pg.gsiz]     == index to next input value to be read
 * ce->c.pg.gb[ce->c.pg.gsiz + 1] == index to next input value to be written
 *
 * also specify the values used by movdd():
 * is.dreg = destination register, where moved value will be placed
 * is.sval = value to be placed in the dest reg
 * is.dmod = value by which to modulus destination register
 *
 * Note: As long as anything has ever been written to the get buffer,
 * we are allowed to read.  This may cause the re-reading of old data.
 *
 */
/* read a value from the input buffer */
void get(void)
{   int32_t value;

    if(!ReadPGbfVal(&(ce->c.pg.pgb_get), &value))
    {   ce->c.c->fl.E = 1;
        return;
    }
    movdd();
    DoFlags();
}

/*
 * n a m e
 *
 * description
 *
 * Returns:
 */
/* void Write2Get(cp, value)  place value in input buffer of cell cp
 * cp->c.pg.pb[cp->c.pg.gsiz]     == index of next output value to be read
 * cp->c.pg.pb[cp->c.pg.gsiz + 1] == index of next output value to be written
 */
/* place value in input buffer of cell cp */
void Write2Get(Pcells cp, int32_t value)
{   Preg greg;
    greg=GetFreeIOBuf(&(cp->c.pg.pgb_get), MaxGetBufSiz);
    *greg=value;
    WritePGbfVal(&(cp->c.pg.pgb_get), MaxGetBufSiz);
}

/*
 * Broad2Get - broadcast value to input buffer of all cells
 *
 * value - value to be broadcast
 */

void Broad2Get(int32_t value)
{   /* V6.02 looped over the slicer queue with `while (tce != tce)`, which
     * is always false, so only the current cell received the value. The
     * loop was probably meant to stop at ce again. Kept as it behaves;
     * a broadcast would be a separate, recorded decision (Phase 3). */
    Write2Get(ce, value);
}

#endif /* IO */

/*
 * clrf 0 clear all cpu flags
 */
void clrf(void)
{   ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z =
        ce->c.c->fl.B = ce->c.c->fl.D = 0;
}

/*
 * clrfi - clear cpu flags associated with CPU cycles
 */
void clrfi(void)
{   ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
}

/*
 * clrrf - clear all cpu CRflags
 */
void clrrf(void)
{   ce->c.c->cf.Se.t = 0;
    ce->c.c->cf.Se.i = IDregs.Se.r[0];
    ce->c.c->cf.De.t = 0;
    ce->c.c->cf.De.i = IDregs.De.r[0];
    ce->c.c->cf.So.t = 0;
    ce->c.c->cf.So.i = IDregs.So.r[0];
    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
}

void togbf(void) /* toggle bits flag */
{   /* V6.02: B = (B)++ % 3, which is unsequenced. Its reference build
     * stored B + 1, then overwrote it with the old B % 3, so B does not
     * change for 0, 1 and 2 (docs/semantics.md, section 1). */
    ce->c.c->fl.B = ce->c.c->fl.B % 3;
    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
}

void togdf(void) /* toggle direction flag */
{   (ce->c.c->fl.D)++;
    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
}

void toger(void) /* toggle segment registers */
{   ++(ce->c.c->cf.Se.t);
    ce->c.c->cf.Se.t %= IDregs.Se.n;
    ce->c.c->cf.Se.i = IDregs.Se.r[(int32_t)(ce->c.c->cf.Se.t)];
    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
}

void togdr(void) /* toggle destination registers */
{   ++(ce->c.c->cf.De.t);
    ce->c.c->cf.De.t %= IDregs.De.n;
    ce->c.c->cf.De.i = IDregs.De.r[(int32_t)(ce->c.c->cf.De.t)];
    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
}

void togsr(void) /* toggle source registers */
{   ++(ce->c.c->cf.So.t);
    ce->c.c->cf.So.t %= IDregs.So.n;
    ce->c.c->cf.So.i = IDregs.So.r[(int32_t)(ce->c.c->cf.So.t)];
    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
}

/*
 * ttime - *(is.dreg) = time
 *
 * is.dreg = destination register, where time will be placed
 *
 * The time is the soup's own clock, in millions of instructions executed
 * (D15, docs/semantics.md section 4). V6.02 read the wall clock in
 * seconds: a creature that timed itself with two ttime then depended on
 * the speed and load of the host, and no run could be repeated.
 */
void ttime(void)
{   *(is.dreg) = (Reg)InstExe.m;
    DoFlags();
}

/* 
 * shl - shift left one bit
 *       *(is.dreg) <<= (Reg) (1 + flaw())
 *
 * is.dreg = destination register, whose bits will be shifted left
 * is.dmod = value by which to modulus destination register
 * is.dran = range within which to contain destination register
 *
 */
void shl(void)
{   *(is.dreg) = tshl32(*(is.dreg), (Reg) (1 + flaw()));
    DoMods();
    DoFlags();
}

/* shr - shift right one bit
 *       *(is.dreg) >>= (Reg) (1 + flaw());
 *
 * is.dreg = destination register, whose bits will be shifted right
 * is.dmod = value by which to modulus destination register
 * is.dran = range within which to contain destination register
 *
 */
void shr(void) /* shift right all bits in register */
{   *(is.dreg) >>= (Reg) (1 + flaw());
    DoMods();
    DoFlags();
}

/* 
 * skip -  if(is.sval) is.iip = 1 else is.iip = is.sval2 = 2;
 *
 * is.sval  = value to test
 * is.sval2 = amount to increment IP (2) if is.sval == 0
 * is.iip   = amount to increment IP (1) if is.sval == 1
 *
 */
void skip(void) /* execute or skip next instruction, if is.sval == 0 */
{   if (!(is.sval))
        is.iip = (int8_t)is.sval2;  /* is.sval2 = 2 to skip next instruction */
    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
}

/* issignal(sig) returns 1 if the signal is found, 0 if not found
 * The entire signal buffer is scanned for a match, returning 1 if a match
 * is found, 0 otherwise
 */
int8_t issignal(int32_t sig)
{   int32_t i;

    for (i = 0; i < ce->c.sig.siz; i++)
        if (ce->c.sig.sig[i] == sig)
            return (int8_t) 1;
    return (int8_t) 0;
}

/* void addsignal(sig) add a signal to the cell's signal buffer
 * The value 0 indicates an empty location in the buffer.
 * The buffer is scanned for the first empty location, if one is
 * found, the new signal is places there.  If there are no empty
 * locations, and the buffer is less than MaxSigBufSiz, the buffer
 * is enlarged by one, and the signal is placed at the end of the buffer.
 * If the buffer is already MaxSigBufSiz, then the all the buffer elements
 * are slid down one position.  The first (oldest) buffer entry is lost
 * and the new signal is added to the end of the buffer.
 */
void addsignal(int32_t sig, Pcells cp)
{   int32_t i;

    for (i = 0; i < cp->c.sig.siz; i++)
        if (cp->c.sig.sig[i] == 0)
        {   cp->c.sig.sig[i] = (int8_t)sig;
            return;
        }
    if (cp->c.sig.siz >= MaxSigBufSiz)
    {   for (i = 0; i < cp->c.sig.siz - 1; i++)
            cp->c.sig.sig[i] = cp->c.sig.sig[i + 1];
    }
    else
    {   cp->c.sig.sig = (int8_t *) trecalloc((void *) cp->c.sig.sig,
            (cp->c.sig.siz + 1) * sizeof(int8_t), cp->c.sig.siz * sizeof(int8_t),
            706);
        (cp->c.sig.siz)++;
    }
    cp->c.sig.sig[cp->c.sig.siz - 1] = (int8_t)sig;
}

/* void remsignal(sig) remove a signal from the cell's signal buffer
 * Arrival order in the buffer is maintained.  The first signal of
 * value sig is deleted from the buffer, and later arriving signals
 * are slid down the buffer to fill it's space, leaving a new empty
 * place at the end of the buffer.  If the named signal is not found
 * an error is reported.
 */
void remsignal(int32_t sig, Pcells cp)
{   int32_t i, found = 0;

    for (i = 0; i < cp->c.sig.siz; i++)
    {   if (!found && (cp->c.sig.sig[i] == sig))
        {   cp->c.sig.sig[i] = 0;
            found = 1;
        }
        if (found && (i < cp->c.sig.siz - 1))
        {   cp->c.sig.sig[i] = cp->c.sig.sig[i + 1];
            cp->c.sig.sig[i + 1] = 0;
        }
    }
    if (!found)
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "Tierra remsignal() error, signal %d not in signal buffer", sig);
        FEError(-721, NOEXIT, NOWRITE, (char *)(&(Fbuf[0])));
    }
}

/* split - create a new cpu
 *
 * is.sval = source value for cpu number
 * is.dval = destination register # for new cpu number
 *
 */
void split(void) /* create a new processor */
{   Cpu *ncpu;

    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
    if (ce->c.n >= MaxCpuPerCell)
    {   ce->c.c->fl.E = 1;
        return;
    }
    if (EcoOn)    /* ecology E counts threads (ecology.c) */
        ExpCount[EXP_SPLIT]++;
    ce->c.ar = (Cpu *) trecalloc((void *) (ce->c.ar),
        (uint32_t) sizeof(Cpu) * (uint32_t) (ce->c.n + 1),
        (uint32_t) sizeof(Cpu) * (uint32_t) ce->c.n, 1902);
    ++(ce->c.n);
    if ((!ce->d.flaw && !ce->d.nonslfmut) && (ce->d.max_cpus < ce->c.n))
        ce->d.max_cpus = ce->c.n;
    ncpu = &(ce->c.ar[ce->c.n - 1]);
    ce->c.c = &(ce->c.ar[ce->c.ac]);
    *(ncpu) = *(ce->c.c);
    InitCpu(ncpu);
    ncpu->parthrdid=ce->c.c->threadid;
    (ncpu->ip)++;
    ncpu->ip = ad(ncpu->ip);
    ncpu->curcallvlcell=ce->c.c->curcallvlcell;
    /* the two threads get 2s and 2s + 1, wrapping (semantics.md 2) */
    ce->c.c->re[is.dval] = tmul32(is.sval, 2);
#ifdef SHADOW
    if (ce->c.d->idf.H)
        ncpu->re[ncpu->re[NUMREG + is.dval]] =
            tadd32(tmul32(is.sval, 2), 1);
    else
#endif /* SHADOW */
        ncpu->re[is.dval] = tadd32(tmul32(is.sval, 2), 1);
    if (ce->c.c->sy.G > -1)
    {   ce->c.sy.sy[ce->c.c->sy.G].ncpu++;
        if (ce->c.sy.sy[ce->c.c->sy.G].sync)
            ce->c.sy.sy[ce->c.c->sy.G].sync++;
    }
}

void slicexit(void)
{   ce->c.c->slicexit = 1;
    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
}

/*
 * The csync instruction permits synchronization of groups of
 * CPUs of an organism.  If a CPU is not yet a member of a
 * synchronization group, then the first time that it executes
 * csync, it will create a new sync group.  The sync group
 * identity is inherited when new CPUs are created by the split
 * instruction.  The only way to add CPUs to a sync group is by
 * splitting of the CPUs, and membership in a sync group is
 * permanent for the life of the CPU.  Once defined, the sync
 * group identity of a CPU can not be changed.
 *
 * Once it is already a member of a sync group, when a CPU
 * executes csync, it will stop executing and wait (losing its
 * time slice(s)), until all of the CPUs of its sync group have
 * also executed csync.  When all of the CPUs of the group have
 * executed csync, then they will all simultaneously begin
 * executing again.  Individual sync groups disappear when all
 * CPUs of the group halt (or join).
 *
 * Returns:
 */
void csync(void) /* synchronize cpus within a cell */
{   int32_t i, group = -1;

    /* if no CPU in this cell has ever synchronized */
    if (!ce->c.sy.n)
    {   ce->c.sy.n = 1;
        ce->c.sy.sy = (Sync *) tcalloc(ce->c.sy.n, sizeof(Sync), 707);
    }

    /* if this CPU is not a member of a sync group */
    if (ce->c.c->sy.G < 0)
    {   /* make and assign new sync group */
        for (i = 0; i < ce->c.sy.n; i++)
            if (!ce->c.sy.sy[i].ncpu)
            {   group = ce->c.c->sy.G = i;
                break;
            }
        if (ce->c.c->sy.G < 0)
        {   ce->c.sy.sy = (Sync *) trecalloc(ce->c.sy.sy,
                (ce->c.sy.n + 1) * sizeof(Sync),
                ce->c.sy.n * sizeof(Sync), 707);
            group = ce->c.c->sy.G = ce->c.sy.n;
            (ce->c.sy.n)++;
        }
        ce->c.sy.sy[group].ncpu = 1;
        return;
    }

    group = ce->c.c->sy.G;

    /* if there is only one CPU in this sync group it can not start a sync */
    if (ce->c.sy.sy[group].ncpu < 2)
        return;

    /* start synchronization */
    if (!(ce->c.c->sy.sync) && !(ce->c.sy.sy[group].sync))
    {   ce->c.c->sy.sync = 1;
        ce->c.sy.sy[group].sync = ce->c.sy.sy[group].ncpu - 1;
    }
    /* if a synchronization has begun, but this CPU has not synched... */
    else if (!(ce->c.c->sy.sync) && ce->c.sy.sy[group].sync)
    {   (ce->c.sy.sy[group].sync)--;
        if (ce->c.sy.sy[group].sync) /* if not all CPU have synchronized yet */
            ce->c.c->sy.sync = 1;
        else /* if this is the last CPU to synchronize */
            for (i = 0; i < ce->c.n; i++)
                if (ce->c.ar[i].sy.G == group)
                    ce->c.ar[i].sy.sync = 0;
    }
    /* the following condition must be an error condition
       it should never occur
     */
    else if (ce->c.c->sy.sync && !(ce->c.sy.sy[group].sync))
    {   ce->c.c->sy.sync = 0;
        tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "Tierra csync(): ce->c.c->sy.sync && !(ce->c.sy.sy[group].sync)");
        FEError(-730, NOEXIT, NOWRITE, (char *)(&(Fbuf[0])));
    }
    /* This condition is an already synchronized CPU trying to sync again,
       it is ignored.  It should never happen
     */
    else if (ce->c.c->sy.sync && ce->c.sy.sy[group].sync)
    {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "Tierra csync(): ce->c.c->sy.sync && ce->c.sy.sy[group].sync");
        FEError(-731, NOEXIT, NOWRITE, (char *)(&(Fbuf[0])));
    }
    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
}

/*
 * halt - destroy  the current cpu, if it is the only cpu, the cell dies
 */
void halt(void)
{   int32_t i, j, group=-1;
    Cpu *cpu;

    if (ce->c.n == 1 && NumCells <= NumCellsMin)
        return;
#ifdef MICRO
    if (ce->c.c->threadid == BrkTrapCondBuf.curbrkdat.MicroCpuI)
    {   GoBrkClr();
        MC_step=1;
        tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "cpu being monitored has halted");
        FEError(-719, NOEXIT, NOWRITE, (char *)(&(Fbuf[0])));
        FEBanner();
        FEStats();
    }
#endif /* MICRO */

    GenExExe(is.oip);

    cpu = ce->c.ar;
#ifdef ERRORTIE
    if (ce->c.n < 1)
        FEError(-712, EXIT, WRITE, "Tierra halt() error: ce->c.n < 1");
#endif /* ERRORTIE */
    if (ce->c.n == 1)  /* cell must die */
    {   ce->c.c->fl.E=0;
        AllocThrdAnaEvent(&(ce->cell_thrdanadat));
        CellHalt = 1;
        ThrdAnaDatColl(1,0, is.oip);
        ReapCell(ce, REAP_HALT);
        return;
    }
    /* if a synchronization is in progress, deal with it before halting */
    group = ce->c.c->sy.G;
    if ((group > -1) && ce->c.sy.sy)
    {   ce->c.sy.sy[group].ncpu--;
        if (!(ce->c.c->sy.sync) && ce->c.sy.sy[group].sync)
        {   ce->c.sy.sy[group].sync--;
            if (ce->c.sy.sy[group].sync) /* if not all CPU have synched yet */
                ce->c.c->sy.sync = 1;
            else /* if this is the last CPU to synchronize */
                for (i = 0; i < ce->c.n; i++)
                    if (ce->c.ar[i].sy.G == group)
                        ce->c.ar[i].sy.sync = 0;
        }
    }
    ce->c.c->fl.E=0;
    AllocThrdAnaEvent(&(ce->cell_thrdanadat));
    extthdcallvlintrvl(ce, ce->c.c);

    /* the following code removes one cpu from the cell */
    ce->c.ar = (Cpu *) tcalloc((uint32_t) (ce->c.n - 1), (uint32_t) sizeof(Cpu), 1902);
    for (i = 0, j = 0; i < ce->c.n - 1; i++, j++)
    {   if (i == ce->c.ac)
            j++;
        ce->c.ar[i] = cpu[j];
    }
    tfree((void *) cpu, ce->c.n * sizeof(Cpu), 1902);
    if((BrkTrapCondBuf.NewCpuI)>(ce->c.ac))
        (BrkTrapCondBuf.NewCpuI)--;
    --(ce->c.n);
    --(ce->c.ac);
    if (ce->c.ac < 0)
        ce->c.ac = ce->c.n - 1;
    ce->c.c = &(ce->c.ar[ce->c.ac]);
    CpuHalt = 1;
}

/*
 * join - destroy a cpu, but never cpu 0, 0 waits for others to exit
 */
void join(void)
{   int32_t i, j, group;
    Cpu *cpu;

    if (!(ce->c.ac))  /* you are cpu 0 */
    {   ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
        if (ce->c.n == 1)  /* there is only one cpu, so you are finished */
        {   TierraWait = 0;
            return;
        }
        if (ce->c.n > 1)  /* must wait */
        {   TierraWait = 1;
            return;
        }
#ifdef ERRORTIE
        FEError(-710, EXIT, WRITE, "Tierra join() error: ce->c.n < 1");
#endif /* ERRORTIE */
    }
#ifdef MICRO
    if (ce->c.c->threadid == BrkTrapCondBuf.curbrkdat.MicroCpuI)
    {   GoBrkClr();
        MC_step=1;
        tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "cpu being monitored has joined");
        FEError(-711, NOEXIT, NOWRITE, (char *)(&(Fbuf[0])));
        FEBanner();
        FEStats();
    }
#endif /* MICRO */
    cpu = ce->c.ar;
#ifdef ERRORTIE
    if (ce->c.n <= 1)
        FEError(-713, EXIT, WRITE, "Tierra join() error: ce->c.n <= 1");
#endif /* ERRORTIE */
    /* if a synchronization is in progress, deal with it before joining */
    group = ce->c.c->sy.G;
    if ((group > -1) && ce->c.sy.sy)
    {   ce->c.sy.sy[group].ncpu--;
        if (!(ce->c.c->sy.sync) && ce->c.sy.sy[group].sync)
        {   ce->c.sy.sy[group].sync--;
            if (ce->c.sy.sy[group].sync) /* if not all CPU have synched yet */
                ce->c.c->sy.sync = 1;
            else /* if this is the last CPU to synchronize */
                for (i = 0; i < ce->c.n; i++)
                    if (ce->c.ar[i].sy.G == group)
                        ce->c.ar[i].sy.sync = 0;
        }
    }
    ce->c.c->fl.E=0;
    if (EcoOn)    /* ecology E counts threads (ecology.c) */
        ExpCount[EXP_JOIN]++;
    AllocThrdAnaEvent(&(ce->cell_thrdanadat));
    /* the following code removes one cpu from the cell */
    ce->c.ar = (Cpu *) tcalloc((uint32_t) (ce->c.n - 1), (uint32_t) sizeof(Cpu), 1902);
    for (i = 0, j = 0; i < ce->c.n - 1; i++, j++)
    {   if (i == ce->c.ac)
            j++;
        ce->c.ar[i] = cpu[j];
    }
    tfree((void *) cpu, ce->c.n * sizeof(Cpu), 1902);
    if((BrkTrapCondBuf.NewCpuI)>(ce->c.ac))
        (BrkTrapCondBuf.NewCpuI)--;
    --(ce->c.n);
    TierraWait = 1;
}

/* 
 * add - add two numbers and store the result in a register
 *       *(is.dreg) = is.sval + is.sval2;
 * is.dreg  = destination register, where calculation will be stored
 * is.sval  = a value that will be added to is.sval2 and placed in dest reg
 * is.sval2 = a value that will be added to is.sval  and placed in dest reg
 * is.dmod  = value by which to modulus destination register
 * is.dran  = range within which to contain destination register
 *
 */
void add(void)
{   *(is.dreg) = tadd32(is.sval, is.sval2);
    DoMods();
    DoFlags();
    DoRPNd();
}

/*
 * mul - multiply two numbers and store the result in a register 
 *       *(is.dreg) = is.sval * is.sval2;
 *
 * is.dreg  = destination register, where calculation will be stored
 * is.sval  = value that will be multiplied by is.sval2 and placed in dest reg
 * is.sval2 = value that will be multiplied by is.sval  and placed in dest reg
 * is.dmod  = value by which to modulus destination register
 * is.dran  = range within which to contain destination register
 */
void mul(void)
{   *(is.dreg) = tmul32(is.sval, is.sval2);
    DoMods();
    DoFlags();
    DoRPNd();
}

/* 
 * idiv - divide two numbers and store the result in a register
 *        *(is.dreg) = is.sval / is.sval2;
 *
 * is.dreg  = destination register, where calculation will be stored
 * is.sval  = value that will be divided by is.sval2 and placed in dest reg
 * is.sval2 = value that will be divided into is.sval and placed in dest reg
 * is.dmod  = value by which to modulus destination register
 * is.dran  = range within which to contain destination register
 *
 */
void idiv(void)
{   int32_t a=~(((uint32_t)(-1))>>1);
    int32_t b=-1;

    if (!is.sval2)
    {   ce->c.c->fl.E = 1;
        *(is.dreg) = tmul32(2, is.sval);
        return;
    }
    (*(is.dreg))=(((is.sval)==a)&&((is.sval2)==b))?
        (is.sval):((is.sval)/is.sval2);
    DoMods();
    DoFlags();
    DoRPNd();
}

/* and - bitwise "and" two numbers and store the result in a register 
 *       *(is.dreg) = is.sval & is.sval2;
 *
 * is.dreg  = destination register, where calculation will be stored
 * is.sval  = value that will be anded by is.sval2 and placed in dest reg
 * is.sval2 = value that will be anded into is.sval and placed in dest reg
 * is.dmod  = value by which to modulus destination register
 * is.dran  = range within which to contain destination register
 */
void and(void)
{/* if (!is.sval2)
    {   ce->c.c->fl.E = 1;
        return;
    }
 */
    *(is.dreg) = is.sval & is.sval2;
    DoMods();
    DoFlags();
    DoRPNd();
}

/* ior - bitwise inclusive or two numbers and store them in register
 *       *(is.dreg) = is.sval | is.sval2;
 *
 * is.dreg  = destination register, where calculation will be stored
 * is.sval  = value that will be ored by is.sval2 and placed in dest reg
 * is.sval2 = value that will be ored into is.sval and placed in dest reg
 * is.dmod  = value by which to modulus destination register
 * is.dran  = range within which to contain destination register
 */
void ior(void)
{   *(is.dreg) = is.sval | is.sval2;
    DoMods();
    DoFlags();
    DoRPNd();
}

/* xor - bitwise exclusive or two numbers and store the result in a register
 *       *(is.dreg) = is.sval ^ is.sval2;
 * is.dreg  = destination register, where calculation will be stored
 * is.sval  = value that will be ored by is.sval2 and placed in dest reg
 * is.sval2 = value that will be ored into is.sval and placed in dest reg
 * is.dmod  = value by which to modulus destination register
 * is.dran  = range within which to contain destination register
 */
void xor(void)
{   *(is.dreg) = is.sval ^ is.sval2;
    DoMods();
    DoFlags();
    DoRPNd();
}

/* offset - multiply two numbers, add them to another,
 *          and store the result in a register
 *
 *          *(is.dreg) = is.sval + (is.sval2 * is.sval3) + flaw();
 *
 * is.dreg  = destination register, where calculation will be stored
 * is.sval  = will be added to (is.sval2 * is.sval3) and placed in dest reg
 * is.sval2 = will be multiplied by is.sval3, and added to is.sval
 * is.sval3 = will be multiplied by is.sval2, and added to is.sval
 * is.dmod  = value by which to modulus destination register
 * is.dran  = range within which to contain destination register
 *
 */
void offset(void)
{   int32_t dreg;
    Pcells cp;

    *(is.dreg) = tadd32(tadd32(is.sval, tmul32(is.sval2, is.sval3)),
        flaw());                 /* wraps modulo 2^32 (semantics.md 2) */
    dreg=*(is.dreg);
    is.odstoffsettype=(uint8_t)WhoIs(&cp, dreg, &(is.odstoffset));
    DoMods();
    DoFlags();
}

/* push - push a value onto the stack
 * is.sval = value to be pushed onto the stack
 */
void push(void)
{   ce->c.c->sp = (ce->c.c->sp + 1) % STACK_SIZE;
    ce->c.c->st[ce->c.c->sp] = tadd32(is.sval, flaw());
    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
}

/* pop - pop a value from the stack into a register
 * is.dreg = destination register, where value popped off stack will go
 * is.dmod = value by which to modulus destination register
 * is.dran = range within which to contain destination register
 */
void pop(void)
{   int32_t adr1;

    DoRPNu();
    adr1 = tadd32(ce->c.c->st[ce->c.c->sp], flaw());

    if((is.dreg)==(&(ce->c.c->ip)))
    {   *(is.dreg)=ad(adr1);
        ce->c.c->retins=1;
    }
    else
        *(is.dreg)=adr1;
    if (!ce->c.c->sp)
        ce->c.c->sp = STACK_SIZE - 1;  /* decr stack pointer */
    else
        --ce->c.c->sp;
    DoMods();
    DoFlags();
}

/*
 * stup()
 *
 * moves stack pointer up the stack, one place
 *
 * Returns: void
 */
void stup(void)
{   ce->c.c->sp = (ce->c.c->sp + 1) % STACK_SIZE;
    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
}

/*
 * stdn()
 *
 * moves stack pointer down the stack, one place
 *
 * Returns: void
 */
void stdn(void)
{   if (!ce->c.c->sp)
        ce->c.c->sp = STACK_SIZE - 1;  /* decr stack pointer */
    else
        --ce->c.c->sp;
    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
}

void tcall(void) /* call template */
{   adrfindtmp(1);
    if(!(ce->c.c->fl.E))
    {   if(is.sval2)
        {   (ce->c.c->callins)=1;
            (ce->c.c->calltcmpstr)=(*(is.dreg))-(is.sval2);
            (ce->c.c->calltcmplen)=is.sval2;
        }
        push();
    }
}

void call(void) /* call address */
{   movdd();
    if(!(ce->c.c->fl.E))
    {   (ce->c.c->callins)=1;
        push();
    }
}

/* void mov() move some data
 * is.mode = form of mov to use
 * see specific movs below for other passed values
 */
void mov(void) /* move some data */
{   switch (is.mode)
    {   case 0:
            movdd();
            break;  /*   direct destination,   direct source */
        case 1:
            movdi();
            break;  /*   direct destination, indirect source */
        case 2:
            movid();
            break;  /* indirect destination,   direct source */
        case 3:
            movii();
            break;  /* indirect destination, indirect source */
    }
}

/* movdd() - inter-register move
 *           *(is.dreg) = is.sval + flaw();
 * is.dreg = destination register, where moved value will be placed
 * is.sval = value to be placed in the dest reg
 * is.dmod = value by which to modulus destination register
 * is.dran = range within which to contain destination register
 */
void movdd(void)
{   DoRPNu();
    *(is.dreg) = is.sval + flaw();
    DoMods();
    DoFlags();
}

/* movid() - move from register to soup
 *           *(is.dins) = is.sval + flaw();
 *
 * is.dval  = address of destination instruction
 * is.dins  = pointer to destination instruction
 * is.sval  = value to be moved to destination instruction
 * is.sval2 = original value of destination instruction
 * is.dtra  = track of destination instruction
 */
void movid(void)
{   int8_t  i8,  *pi8s=0, *pi8d;
    int16_t i16;
    int32_t NumBytes=0, i, coffset;
    Ints i32;
    MemThrdAnaDat *memthrdanadat=&(ce->cell_thrdanadat);
    Pcells *clist;
    int32_t nclist;

    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
    switch (ce->c.d->mn[5])
    {   case 0:    /* movid() */
        {   if (ce->c.d->idf.B)
            {   switch (ce->c.c->fl.B)
                {   case 0:
                        goto byte4;
                    case 1:
                        goto byte2;
                    /* case 2: default to byte1; */
                }
            }
            NumBytes = 1;
            i8 = (int8_t)tadd32(is.sval, flaw());
            pi8s = &i8;
            break;
        }
        case '2':  /* movid2() */
        {   byte2:
            NumBytes = 2;
            i16 = (int16_t)tadd32(is.sval, flaw());
            pi8s = (int8_t *) &i16;
            break;
        }
        case '4':  /* movid4() */
        {   byte4:
            NumBytes = 4;
            i32 = (Ints)tadd32(is.sval, flaw());
            pi8s = (int8_t *) &i32;
            break;
        }
    }
    nclist=0;
    clist=NULL;
    for (i = 0; i < NumBytes; i++)
    {   if ((0 <= is.dval && is.dval < SoupSize)
#ifdef WRITEPROT
            && PrivWrite(ce, is.dval)
#endif /* WRITEPROT */
            )
        {   pi8d = (int8_t *) is.dins;   /* byte-wise movement is necessary */
            *pi8d = *(pi8s + i);      /* to avoid alignment problems */
            if ((ce->md.s)&&(((is.dval)>=(ce->md.p))&&
                ((is.dval)<((ce->md.p)+(ce->md.s)))))
            {   coffset = is.dval - ce->md.p;
                if (!ce->d.mov_daught)
                    ce->d.MovOffMin = ce->d.MovOffMax = coffset;
                if (coffset < ce->d.MovOffMin)
                    ce->d.MovOffMin = coffset;
                if (coffset > ce->d.MovOffMax)
                    ce->d.MovOffMax = coffset;
                ce->d.mov_daught++;
#ifdef ERRORTIE
                if (ce->d.MovOffMin < 0)
                {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                        "Tierra movid() error: ce->d.MovOffMin = %d",
                        ce->d.MovOffMin);
                    FEError(-722, EXIT, WRITE, (char *)(&(Fbuf[0])));
                }
                if (ce->d.MovOffMin >= ce->md.s)
                {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                "Tierra movid() error: ce->d.MovOffMin = %d  ce->md.s = %d",
                    ce->d.MovOffMin, ce->md.s);
                    FEError(-723, EXIT, WRITE, (char *)(&(Fbuf[0])));
                }
                if (ce->d.MovOffMax < 0)
                {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                "Tierra movid() error: ce->d.MovOffMax = %d",
                    ce->d.MovOffMax);
                    FEError(-724, EXIT, WRITE, (char *)(&(Fbuf[0])));
                }
                if (ce->d.MovOffMax >= ce->md.s)
                {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                "Tierra movid() error: ce->d.MovOffMax = %d  ce->md.s = %d",
                        ce->d.MovOffMax, ce->md.s);
                    FEError(-725, EXIT, WRITE, (char *)(&(Fbuf[0])));
                }
#endif /* ERRORTIE */
            }
            else if(GeneBnker&&((*(is.dins))!=(is.sval2)))
                MutBookeep(is.dval,1,&clist,&nclist);
            AllocSoupUpdEvent(memthrdanadat, -1, is.dval);
        }
        else
            ce->c.c->fl.E = 1;
        is.dval++;
        is.dval = ad(is.dval);
        is.dins = &soup[is.dval];
        is.sval2 = *(is.dins);
    }
    CellMutBookeep(clist,nclist);
}

/* movdi - move from soup to register
 *         *(is.dreg) = *(is.sins) + flaw();
 *
 * is.sins = pointer to source instruction
 * is.sval = soup address of source instruction
 * is.dreg = destination register, where moved value will be placed
 * is.dmod = value by which to modulus destination register
 * is.dran = range within which to contain destination register
 * is.stra  = track of source instruction
 */
void movdi(void)
{   int8_t  i8, *pi8d;
    int16_t i16;
    int32_t NumBytes, i, j, src, sizcls;
    Ints i32;
    Pcells cp;

    src=is.sval;
    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
    switch(ce->c.d->mn[5])
    {   case '2':
            sizcls=1;
            break;
        case '4':
            sizcls=0;
            break;
        default:
        {   sizcls=(ce->c.d->idf.B)?(ce->c.c->fl.B):2;
            break;
        }
    }
    switch(sizcls)
    {   case 0:
        {   NumBytes=sizeof(i32);
            pi8d=(int8_t *)&i32;
            break;
        }
        case 1:
        {   NumBytes = sizeof(i16);
            pi8d=(int8_t *)&i16;
            break;
        }
        default:
        {   NumBytes=sizeof(i8);
            pi8d=(int8_t *)&i8;
            break;
        }
    }
    for(i=0,j=0; i<NumBytes; i++,j++)
    {
#ifdef READPROT
        if (PrivRead(ce, is.sval))
#endif /* READPROT */
            pi8d[j]=(int8_t)((*((int8_t *)is.sins))+flaw());
#ifdef READPROT
        else
        {   ce->c.c->fl.E=1;
            break;
        }
#endif /* READPROT */
        (is.sval)++;
        is.sval=ad(is.sval);
        is.sins=&soup[is.sval];
    }
    if(!(ce->c.c->fl.E))
    {   if(NumBytes==1)
            *(is.dreg)=i8;
        else if(NumBytes==2)
            *(is.dreg)=i16;
        else if(NumBytes==4)
        {   *(is.dreg)=(int32_t)i32;
            is.oi32a=(uint32_t)i32;
            is.odstoffsettype=(uint8_t)WhoIs(&cp, src, &(is.odstoffset));
        }
        DoFlags();
        DoMods();
    }
}

/* movii - move data from soup to soup
 *         *(is.dins) = *(is.sins);
 *
 * is.dval  = address of destination instruction
 * is.dins  = pointer to destination instruction
 * is.sval  = address of source instruction
 * is.sins  = pointer to source instruction
 * is.dtra  = track of destination instruction
 * is.stra  = track of source instruction
 * is.sval2 = original value of destination instruction
 */
void movii(void)
{   int32_t NumBytes=0;

    switch (ce->c.d->mn[5])
    {   case 0:    /* movii() */
        {   NumBytes = 1;
            break;
        }
        case '2':  /* movii2() */
        {   NumBytes = 2;
            break;
        }
        case '4':  /* movii4() */
        {   NumBytes = 4;
            break;
        }
    }
    MovCopy(NumBytes, 0);
}

/*
 * MovCopy - the copy of movii, NumBytes instructions, each written as the
 *           source XOR xmask (0 for movii; movix, s1a.c, passes the
 *           low InstBitNum bits of dx)
 */
void MovCopy(int32_t NumBytes, int32_t xmask)
{   int32_t i, coffset;
    int32_t srccpysegofst, dstcpysegofst;
    MemThrdAnaDat *memthrdanadat=&(ce->cell_thrdanadat);
    Pcells *clist;
    int32_t nclist;

    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
    nclist=0;
    clist=NULL;
    for (i = 0; i < NumBytes; i++)
    {   if ((is.dval != is.sval)
#ifdef WRITEPROT
            && PrivWrite(ce, is.dval)
#endif /* WRITEPROT */
#ifdef READPROT
            && PrivRead(ce, is.sval)
#endif /* READPROT */
            && (0 <= is.dval && is.dval < SoupSize)
            && (0 <= is.sval && is.sval < SoupSize))
        {   *(is.dins) = (Instruction)(*(is.sins) ^ xmask);
            if (RateMovMut && ++CountMovMut >= RateMovMut)
            {   mut_site(soup + ad(is.dval), is.dtra);
                CountMovMut = tlrand() % RateMovMut;
                TotMovMut++;
                ce->d.nonslfmut=1;
            }

            srccpysegofst=(is.sval)-(ce->mm.p);
            dstcpysegofst=(is.dval)-(ce->mm.p);
            ThrdAnaDatCollMov(srccpysegofst, is.sval, is.dval);
            if (GeneBnker && WatchMov)
                GenExMov(is.dval, is.sval,
                    srccpysegofst, dstcpysegofst);
            AllocSoupUpdEvent(memthrdanadat, is.sval, is.dval);

            if((ce->md.s)&&((is.dval)>=(ce->md.p))&&
                ((is.dval)<((ce->md.p)+(ce->md.s))))
            {   coffset = is.dval - ce->md.p;
                if (!ce->d.mov_daught)
                    ce->d.MovOffMin = ce->d.MovOffMax = coffset;
                if (coffset < ce->d.MovOffMin)
                    ce->d.MovOffMin = coffset;
                if (coffset > ce->d.MovOffMax)
                    ce->d.MovOffMax = coffset;
                ce->d.mov_daught++;
#ifdef ERRORTIE
                if (ce->d.MovOffMin < 0)
                {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                        "Tierra movid() error: ce->d.MovOffMin = %d",
                        ce->d.MovOffMin);
                    FEError(-726, EXIT, WRITE, (char *)(&(Fbuf[0])));
                }
                if (ce->d.MovOffMin >= ce->md.s)
                {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                "Tierra movid() error: ce->d.MovOffMin = %d  ce->md.s = %d",
                        ce->d.MovOffMin, ce->md.s);
                    FEError(-727, EXIT, WRITE, (char *)(&(Fbuf[0])));
                }
                if (ce->d.MovOffMax < 0)
                {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                "Tierra movid() error: ce->d.MovOffMax = %d",
                        ce->d.MovOffMax);
                    FEError(-728, EXIT, WRITE, (char *)(&(Fbuf[0])));
                }
                if (ce->d.MovOffMax >= ce->md.s)
                {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                "Tierra movid() error: ce->d.MovOffMax = %d  ce->md.s = %d",
                        ce->d.MovOffMax, ce->md.s);
                    FEError(-729, EXIT, WRITE, (char *)(&(Fbuf[0])));
                }
#endif /* ERRORTIE */
            }
            else if (GeneBnker&&((*(is.dins))!=(is.sval2)))
                MutBookeep(is.dval,1,&clist,&nclist);
        }
        else
            ce->c.c->fl.E = 1;
        is.dval++;
        is.sval++;
        is.dval = ad(is.dval);
        is.sval = ad(is.sval);
        is.dins = &soup[is.dval];
        is.sins = &soup[is.sval];
        is.sval2 = *(is.dins);
    }           /* end of for loop */
    CellMutBookeep(clist,nclist);
}

/* adr - find address of a template
 * is.mode  = search mode: 1 = forward, 2 = backward, 0 = outward
 * is.mode2 =  preference: 1 = forward, 2 = backward, and return for
 *        direction found: 1 = forward, 2 = backward, 3 = both, 0 = none
 * is.dval  = starting address for forward search
 *                and return for finish address
 * is.dval2 = starting address for backward search
 *                and return for finish address
 * is.dreg  = destination register where target address will be stored
 * is.dreg2 = destination register where template size will be stored
 * is.dreg3 = destination register where offset of target will be stored
 * is.sval  = return address if template size = 0
 * is.sval2 = template size, 0 = no template
 * is.sval3 = search limit, and return for distance actually searched
 * is.dmod  = modulus value for is.dreg
 * is.dmod2 = modulus value for is.dreg2
 * is.dmod3 = modulus value for is.dreg3
 * is.dran  = range to maintain for is.dreg
 * is.dran2 = range to maintain for is.dreg2
 * is.dran3 = range to maintain for is.dreg3
 */
void adr(void) /* find address of a template */
{   adrfindtmp(0);
}

/* adrfindtmp - find address of a template
 *
 * tmpcall - 1 = called for "call" with template
 */
static void adrfindtmp(int32_t tmpcall) /* find address of a template */
{   int32_t adrt=0, tval;

    if (!is.sval2)
    {   *(is.dreg) = is.sval;  /* source template missing */
        is.dmod = is.dran = 0;
        is.dmod2 = is.dran2 = 0;
        is.dmod3 = is.dran3 = 0;
        return;
    }
    if (ce->c.d->idf.P)
    {   tval = tadd32(3, flaw());
        ce->c.c->re[mo(tval, NUMREG)] = tadd32(ce->c.c->re[0], flaw());
    }
    if (!is.mode)  /* outward search */
        adrt = ctemplate(&is.dval, &is.dval2, &is.sval3,
            &is.mode2, is.sval2, 'o', tmpcall);
    else if (is.mode == 1)  /* forward search */
        adrt = ctemplate(&is.dval, &is.dval2, &is.sval3,
            &is.mode2, is.sval2, 'f', tmpcall);
    else if (is.mode == 2)  /* backward search */
        adrt = ctemplate(&is.dval, &is.dval2, &is.sval3,
            &is.mode2, is.sval2, 'b', tmpcall);
    if (adrt < 0)  /* target template not found */
    {   is.iip = is.sval2 + 1;  /* skip IP over source template */
        ce->c.c->fl.E = 1;
        is.dmod = is.dran = 0;
        is.dmod2 = is.dran2 = 0;
        is.dmod3 = is.dran3 = 0;
        return;
    }
    *(is.dreg3) = is.sval3;
    DoMods3();
    *(is.dreg2) = is.sval2;
    DoMods2();
    *(is.dreg) = adrt;
    DoMods();

    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
    return;
}

/* malchm - allocate space and protect it
 * is.dreg  = destination register where allocated address is stored
 * is.sval  = requested size of block for mal()
 * is.sval2 = flawed size of block
 * is.sval3 = suggested address, and allocated address
 * is.mode  = memory protection mode (rwx), probably MemModeProt
 * is.mode2 = memory allocation mode for mal()
 */
void malchm(void) /* allocate space and protect it */
{   /* is.sval = requested size of block, is.sval2 = flawed size of block */
    /* is.sval3 = suggested address, & returned address */
    /* is.dreg = location of block, is.mode2 = allocation style */

    DoRPNu();
    if (is.sval < MinCellSize || is.sval >= SoupSize)
    {   ce->c.c->fl.E = 1;
        return;
    }
    if (!(is.sval2 = mal(&(is.sval3), is.sval, is.mode2)))
    {   ce->c.c->fl.E = 1;
        return;
    }
    *(is.dreg) = is.sval3;

    /* is.sval3 = location of chmoded block */
    /* is.sval2 = size of chmoded block */
    /* is.mode  = chmod mode, unix notation, e.g. 7 = full protection */

    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
}

/* divide - cell division
 * is.sval  = eject genome from soup = !0, 0 = leave in soup, in network
 *            version, daughter goes to IP address specified by is.sval
 * is.sval2 = offset of IP into daughter's genome NOTE currently disabled
 * is.sval3 = network version: destination port
 * is.mode  = divide mode (3 steps)
 */
void divide(void) /* cell division */
{   Pcells nc;                  /* pointer to the new cell */
    int32_t i, DGenMemSiz, Thresh, index = -1, cpu, ship;

    DGenMemSiz = ce->d.MovOffMax - ce->d.MovOffMin + 1;
    Thresh = (int32_t) (ce->md.s * MovPropThrDiv * PLOIDY);
    if (ce->md.s < MinCellSize || DGenMemSiz < MinGenMemSiz ||
        DGenMemSiz < Thresh || ce->d.mov_daught < Thresh)
    {   ce->c.c->fl.E = 1;
        return;
    }

    if (DivSameSiz)
    {   if (ce->mm.s != ce->md.s)
        {   ce->c.c->fl.E = 1;
            return;
        } /* in tsetup.c: if (DivSameGen) DivSameSiz = 1; */
        if ((DivSameGen) &&
            ((ce->d.mg.s != DGenMemSiz) ||
            (ce->d.mg.p != ce->d.MovOffMin) ||
            (!IsSameGen(ce->d.mg.s, soup + ce->md.p + ce->d.MovOffMin,
            soup + ce->mm.p + ce->d.mg.p))))
        {   ce->c.c->fl.E = 1;
            return;
        }
    }

    /* divide with a node address (Phase 7b, soups run with netdivide):
     * checked before anything changes, as in V6.02's network version; -2
     * when not used, -1 for an address that is no node */
    ship = (is.mode == 2 && !EcoDivc) ? MsDivideTarget(is.sval) : -2;
    if (ship == -1)
    {   ce->c.c->fl.E = 1;
        return;
    }

    switch (is.mode)
    {   case 0:  /* create cpu */
        {   if ((ce->d.ne.a == ce->q.htis.a) &&
                (ce->d.ne.i == ce->q.htis.i))
                /* if there is no cpu (first call to div 0) */
            {   nc = GetFreeCell();
                nc->ld = 1;
                nc->mm = ce->md;
                HostMapSync(nc);    /* hostmap.c (Phase 3b) */
                nc->d.dm = 1;
                nc->d.genome = soup + nc->mm.p;
                ce->d.ne = nc->q.htis;
                for (cpu = 0; cpu < nc->c.n; cpu++)
                {   nc->c.c = &(nc->c.ar[cpu]);
                    nc->c.c->ip = nc->mm.p;
                    if (!(ce->c.d->idf.C))
                    {   /* nc->c.c->ip += mo(is.sval2, nc->mm.s);
                           nc->c.c->ip = ad(nc->c.c->ip); */
                        for (i = 0; i < NUMREG; i++)
                            nc->c.c->re[i] = ce->c.c->re[i];
                    }
                }
            }
            else
                /* if there is a cpu (second call to div 0) */
            {   nc = &cells[ce->d.ne.a][ce->d.ne.i];
                if (nc->d.is)  /* call to div 0 after call to div 1 */
                {   RmvFrmSlicer(nc);
                    nc->d.is = 0;
                }
                else /* two sequential calls to div 0, error */
                {   ce->c.c->fl.E = 1;
                    return;
                }
            }
            break;
        }
        case 1:  /* start cpu */
        {   if ((ce->d.ne.a == ce->q.htis.a) &&
                (ce->d.ne.i == ce->q.htis.i))
                /* if there is no cpu, div 1 before div 0 */
            {   nc = GetFreeCell();
                nc->ld = 1;
                nc->mm = ce->md;
                HostMapSync(nc);    /* hostmap.c (Phase 3b) */
                nc->d.dm = 1;
                nc->d.genome = soup + nc->mm.p;
                ce->d.ne = nc->q.htis;
                for (cpu = 0; cpu < nc->c.n; cpu++)
                {   nc->c.c = &(nc->c.ar[cpu]);
                    nc->c.c->ip = nc->mm.p;
                    if (!(ce->c.d->idf.C))
                    {/* nc->c.c->ip += mo(is.sval2, nc->mm.s);
                        nc->c.c->ip = ad(nc->c.c->ip); */
                        for (i = 0; i < NUMREG; i++)
                            nc->c.c->re[i] = ce->c.c->re[i];
                    }
                }
            }
            else  /* if there is already a cpu, make pointers to it */
                nc = &cells[ce->d.ne.a][ce->d.ne.i];
            if (nc->d.is)  /* 2nd call to div 1, cpu is already started */
            {   RmvFrmSlicer(nc);
                nc->d.is = 0;
            }
            else
                /* not 2nd call to div 1, cpu is not already started */
            {   EntBotSlicer(nc);
                nc->d.is = 1;
            }
            break;
        }
        case 2:  /* split cells */
        {   bool join;  /* ecology E: divc, the daughter joins the colony */

            GeneticOps();
            DGenMemSiz = ce->d.MovOffMax - ce->d.MovOffMin + 1;
            if (ce->md.s < MinCellSize || DGenMemSiz < MinGenMemSiz)
            {   ce->c.c->fl.E = 1;
                return;
            }
            join = EcoOn && EcoJoins(ce);


            if ((ce->d.ne.a == ce->q.htis.a) &&
                (ce->d.ne.i == ce->q.htis.i))
                /* if there is no cpu, div 2 before div 0 */
            {   nc = GetFreeCell();
                nc->ld = 1;
                nc->mm = ce->md;
                HostMapSync(nc);    /* hostmap.c (Phase 3b) */
                nc->d.mg.p = ce->d.MovOffMin;
                nc->d.mg.s = DGenMemSiz;
                nc->d.genome = soup + nc->mm.p;
                for (cpu = 0; cpu < nc->c.n; cpu++)
                {   nc->c.c = &(nc->c.ar[cpu]);
                    nc->c.c->ip = nc->mm.p;
                    if (!(ce->c.d->idf.C))
                    {/* nc->c.c->ip += mo(is.sval2, nc->mm.s);
                        nc->c.c->ip = ad(nc->c.c->ip); */
                        for (i = 0; i < NUMREG; i++)
                            nc->c.c->re[i] = ce->c.c->re[i];
                    }
                }
            }
            else
                nc = &cells[ce->d.ne.a][ce->d.ne.i];
            if (!nc->d.is)  /* no slicer, div 2 before div 1 */
            {   EntBotSlicer(nc);
                if (!join)  /* a member has no reaper entry */
                    EntBotReaper(nc);
                nc->d.is = 1;
            }
            ce->md.s = ce->md.p = 0;
            HostMapSync(ce);    /* hostmap.c (Phase 3b) */
            ce->d.ne = ce->q.htis;  /* clean up if div 0 or 1 before 2 */
            nc->d.dm = 0;

            if (EcoOn)
                EcoDownRpr(ce);     /* the colony's entry */
            else
                DownReperIf(ce);
            DivideBookeep(ce, nc, index);
            if (EcoOn)
                EcoDivided(ce, nc, join);

#ifdef EXEINSTSIZTIMSLC
            nc->d.PExeSegSiz=ce->d.ExeSegSiz;
#endif /* EXEINSTSIZTIMSLC */

            if((is.mode==2)&&(ship>=0)&&MsShipDaughter(nc, ship))
                ReapCell(nc, REAP_MIGRATE);     /* shipped (7b) */
            else if((is.mode==2)&&!EcoDivc&&MsEmigrate(nc))  /* island */
                ReapCell(nc, REAP_MIGRATE);
            else if((is.mode==2)&&!join&&(EjectRate)&&
                (!(tlrand()%EjectRate)))
                ReapCell(nc, REAP_NON_NET_EJECT);
#ifdef EXEINSTSIZTIMSLC
            else
                AllocCellGenBits(nc);
#endif /* EXEINSTSIZTIMSLC */
            is.divide=1;
        }
    }       /* switch */


    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
}


/*
 * GetFreeCell - gets a free cell structure from the cells array
 *
 * Returns: pointer to the new free cell structure
 */
Pcells GetFreeCell(void)
{   Pcells fc=0;
    int32_t i, j=0, found = 0;

    /* ecology E: artifact records are in use besides NumCells */
    if (++NumCells + (EcoOn ? EcoArtNum() : 0) > CellsSize - 2)
        CheckCells();
    for (i = 0; i < NumCelAr; i++)  /* find unoccupied cell struct */
    {   for (j = 0; j < CelArSiz; j++)
        {
#ifdef ERRORTIE
            if (i * j >= CellsSize)
                FEError(-718, EXIT, WRITE,
                    "Tierra GetFreeCell() error, exiting");
#endif
            if (!cells[i][j].ld)
            {   found = 1;
                fc = &cells[i][j];
                break;
            }
        }
        if (found)
            break;
    }
    InitCell(i, j, fc);
    WorldBirth((uint32_t)i, (uint32_t)j);    /* world.c (world W) */
    EcoBirth((uint32_t)i, (uint32_t)j);      /* ecology.c (E) */
    return fc;
}

/*
 * CheckCells - check and adjust cell structure memory allocation if necessary
 */
void CheckCells(void)
{   int32_t j;
    CellInd htis, mtis = { 0 };  /* mtis: set and used only with MicroSlice */


#ifdef ERRORTIE
        tsnprintf((char *)(&(Buff[0])), TARRAYSIZE(Buff),"%s%d%s%d\n",
            "in_div CheckCells: recalloc, NumCells = ",
            NumCells,"    old CellsSize = ",CellsSize);
        FEPrintf(MSG_X, MSG_Y, 0, 0, (char *)(&(Buff[0])));
#endif /* ERRORTIE */

    htis.a = ce->q.htis.a;
    htis.i = ce->q.htis.i;
    if(BrkTrapCondBuf.curbrkdat.MicroSlice)
    {   mtis.a=BrkTrapCondBuf.curbrkdat.MicroSlice->q.htis.a;
        mtis.i=BrkTrapCondBuf.curbrkdat.MicroSlice->q.htis.i;
    }

    NumCelAr++;
    cells = (Pcells Fp) trecalloc((void *) cells,
        (uint32_t) sizeof(Pcells) * (uint32_t) NumCelAr,
        (uint32_t) sizeof(Pcells) * (uint32_t) (NumCelAr - 1), 1900);
    CellsSize = NumCelAr * CelArSiz;
    cells[NumCelAr - 1] = (Pcells) tcalloc(CelArSiz, sizeof(TCell), 1901);

#ifdef ERRORTIE
        tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
            "%s new CellsSize = %d\n", Buff, CellsSize);
        FEPrintf(MSG_X, MSG_Y + 1, 0, 0, (char *)(&(Fbuf[0])));
#endif /* ERRORTIE */

    for (j = 0; j < CelArSiz; j++)
        InitCell(NumCelAr - 1, j, &cells[NumCelAr - 1][j]);

    ce = &cells[htis.a][htis.i];
    if(BrkTrapCondBuf.curbrkdat.MicroSlice)
        BrkTrapCondBuf.curbrkdat.MicroSlice=&cells[mtis.a][mtis.i];
}

/*
 * flaw - introduce instruction operation flaw at appropriate intervals
 *        returns  1 if randomly generated integer is even - for increment
 *                -1 if randomly generated integer is odd  - for decrement
 */
int32_t flaw(void)
{   if (RateFlaw && ++CountFlaw >= RateFlaw)
    {   CountFlaw = tlrand() % RateFlaw;
        TotFlaw++;
        ce->d.flaw++;
        ce->d.nonslfmut=1;
        if (tcrand() % 2)
            return 1;
        return -1;
    }
    return 0;
}

/*
 * tsoup_probe - the instruction at address a, for the NOP probes of
 *               ctemplate, which can start up to a few slots outside the
 *               soup (pputicc starts at mm.p + mm.s and mm.p - 1).
 *
 * V6.02 read soup[a] there without wrapping: bytes of the heap around the
 * soup, which in every reference case were 0. A slot outside [0, SoupSize)
 * therefore reads as instruction 0 here, which reproduces V6.02 without
 * depending on the heap (docs/semantics.md, section 3; decided 2026-11-30).
 * Wrapping with ad() is the likely intent; it is a separate change.
 */
static inline Instruction tsoup_probe(int32_t a)
{   return (a >= 0 && a < SoupSize) ? soup[a] : 0;
}

/*
 * The address steps of ctemplate without a division (Phase 3b, step 5).
 * ad() divides by SoupSize; inside the soup a step needs no wrapping, and
 * anywhere else these fall back to ad(), so each returns exactly ad(x+1),
 * ad(x-1) or soup[ad(x+i)].
 */
static inline int32_t ad_inc(int32_t x)
{   return (x >= 0 && x < SoupSize - 1) ? x + 1 : ad(x + 1);
}

static inline int32_t ad_dec(int32_t x)
{   return (x > 0 && x < SoupSize) ? x - 1 : ad(x - 1);
}

/* the tz instructions from x on match the template from o on, as nop0 and
 * nop1 complements (o + i and x + i wrapped with ad) */
static inline bool tmatch(int32_t o, int32_t x, int32_t tz)
{   int32_t i;

    if (o >= 0 && x >= 0 && o <= SoupSize - tz && x <= SoupSize - tz)
    {   for (i = 0; i < tz; i++)
            if (soup[o + i] + soup[x + i] - NopS)
                return false;
        return true;
    }
    for (i = 0; i < tz; i++)
        if (soup[ad(o + i)] + soup[ad(x + i)] - NopS)
            return false;
    return true;
}

/* ctemplate - search in specified direction for nop template return 
 *             address, 
 *
 * NOTE: ce->c.c->ip must point to the instruction being executed
 *
 * f    - starting address for forward search
 * b    - starting address for backward search
 * slim - search limit
 * mode - preference for forward (1) or backward (2) target if both
 *        are found
 * tz   - template size
 * dir  - direction of search, f = forward, b = backward, o = out
 * tmpcall - 1 = called for "call" with template
 *
 * returns: address of instruction following target template
 *          *f    - ending address for forward search
 *          *b    - ending address for backward search
 *          *slim - distance searched
 *          *mode - 0 not found
 *                - 1 fwd match found
 *                - 2 bkwd match found
 *                - 3 fwd and bkwd matches found ?
 */
int32_t ctemplate(
    int32_t *f,
    int32_t *b,
    int32_t *slim,
    int8_t *mode, /* preference for forward (1) or backward (2) target */
    int32_t tz,
    int32_t dir,
    int32_t tmpcall)
{   int32_t o, l = 1, adrt;
    /* Work on copies of *f, *b, *slim and *mode, written back at finish:
     * a store through these pointers may alias SoupSize, Nop0, Nop1 or
     * soup, and made the compiler reload them at every position (Phase
     * 3b, step 5). The only caller passes fields of is, which nothing
     * called in between (flaw, the inline probes) reads or writes. */
    int32_t fv = *f, bv = *b, slimv = *slim;
    int8_t modev = *mode;
    [[maybe_unused]] int32_t i = 0;  /* only with READPROT */
    int32_t fmatch = 0, bmatch = 0;
    int8_t df=0, db=0;

    if ((tz < MinTemplSize) || (tz > SoupSize))
    {   adrt = -1;
        modev = 0;
        goto finish;
    }
    if ((int8_t) dir == 'o')  /* both directions */
        df = db = 1;
    else if ((int8_t) dir == 'f')  /* forward only */
    {   df = 1;
        db = 0;
    }
    else if ((int8_t) dir == 'b')  /* backwards only */
    {   df = 0;
        db = 1;
    }
    o = ad(ce->c.c->ip + 1);
    while (1)
    {   while (1) /* this skips code that are not templates (NOPs) */
        {
            if ((df &&  /* forward */
                    (tsoup_probe(fv) == Nop0 || tsoup_probe(fv) == Nop1)
#ifdef READPROT
                    && PrivRead(ce, fv)
#endif /* READPROT */
                )
                || (db &&  /* backward */
                    (tsoup_probe(bv) == Nop0 || tsoup_probe(bv) == Nop1)
#ifdef READPROT
                    && PrivRead(ce, bv)
#endif /* READPROT */
                ))
                break;
            if (df)
                fv = ad_inc(fv);
            if (db)
                bv = ad_dec(bv);
            l++;
            if (l > slimv)  /* if we exceed the search limit abort */
                goto notfound;
        } /* inner while(1) this skips code that are not templates */

        /* forward */
        if (df && (tsoup_probe(fv) == Nop0  /* if NOPs */
                || tsoup_probe(fv) == Nop1))
        {
#ifdef READPROT
            fmatch = 1;
            for (i = 0; i < tz; i++)  /* over the full template size */
            {
                if (soup[ad(o + i)] +
                    soup[ad(fv + i)] - NopS
#ifdef READPROT
                    || !PrivRead(ce, ad(fv + i))
#endif /* READPROT */
                    )
                {   fmatch = 0;
                    break;
                }
            }
#else /* READPROT */
            fmatch = tmatch(o, fv, tz);
#endif /* READPROT */
        }
        else
            fmatch = 0;

        /* backward */
        if (db && (tsoup_probe(bv) == Nop0  /* if NOPs */
                || tsoup_probe(bv) == Nop1))
        {
#ifdef READPROT
            bmatch = 1;
            for (i = 0; i < tz; i++)  /* over the full template size */
            {
                if (soup[ad(o + i)] +
                    soup[ad(bv + i)] - NopS
#ifdef READPROT
                    || !PrivRead(ce, ad(bv + i))
#endif /* READPROT */
                    )
                {   bmatch = 0;
                    break;
                }
            }
#else /* READPROT */
            bmatch = tmatch(o, bv, tz);
#endif /* READPROT */
        }
        else
            bmatch = 0;

        if (fmatch && bmatch)
        {   if (modev == 1)
            {   fv += flaw();
                adrt = ad(fv + tz);
                modev = 3;
                goto finish;
            }
            else if (modev == 2)
            {   bv += flaw();
                adrt = ad(bv + tz);
                modev = 3;
                goto finish;
            }
        }
        else if (fmatch)
        {   fv += flaw();
            adrt = ad(fv + tz);
            modev = 1;
            goto finish;
        }
        else if (bmatch)
        {   bv += flaw();
            adrt = ad(bv + tz);
            modev = 2;
            goto finish;
        }
        if (db) /* increment search pointers, backward and forward */
            bv = ad_dec(bv);
        if (df)
            fv = ad_inc(fv);
        l++;
        if (l > slimv)  /* if we exceed the search limit abort */
            goto notfound;
    }           /* outermost while(1) */
    notfound:
    adrt = -1;
    modev = 0;
    if (RamSize || AgoraOn)     /* RAM's artifacts (AD22, ecology.c),
                                   then the agora's entries (AD5) */
    {   int32_t ag = EcoRamFind(o, tz);

        if (ag < 0 && AgoraOn)
            ag = AgoraFind(o, tz);
        if (ag >= 0)
        {   fv = ag + flaw();
            adrt = ad(fv + tz);
            modev = 1;
        }
    }
    finish:
    *f = fv;
    *b = bv;
    *mode = modev;
    *slim = l;
    if (GeneBnker && WatchTem)
    {   if (adrt >= 0)
            GenExTemp(ad(adrt - tz), tz, tmpcall, 0);
    }
    return adrt;  /* address of instruction following target template */
}

/*
 * getregs - copy registers of other cpu into current cpu
 * is.sval - 0 - previous cpu
 *           1 - next cpu
 *           2 - random cpu
 */
void getregs(void)
{   int32_t i, s=0, d = ce->c.ac;

    ce->c.c->fl.E = ce->c.c->fl.S = ce->c.c->fl.Z = 0;
    if (ce->c.n < 2)
    {
#ifdef ERRORTIE
        FEError(-720, EXIT, WRITE, "Tierra getregs() error: ce->c.n < 2");
#endif /* ERRORTIE */
        ce->c.c->fl.E = 1;
        return;
    }
    switch (is.sval)
    {   case 0:
        {   if (d)
                s = d - 1;
            else
                s = ce->c.n - 1;
            break;
        }
    case 1:
        {   if (d < ce->c.n - 1)
                s = d + 1;
            else
                s = 0;
            break;
        }
    case 2:
        {   do
            {   s = (int8_t) tcrand() % ce->c.n;
            }
            while (s == d);
            break;
        }
    default:
        break;
    }
    for (i = 0; i < ALOC_REG; i++)
        ce->c.c->re[i] = ce->c.ar[s].re[i];
}
