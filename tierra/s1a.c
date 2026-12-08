/* s1a.c - the S1-A instructions (self-improvement sketch, section 9.1)
 *
 *   movix  [ax] = [bx] XOR (dx & mask), mask = the low InstBitNum bits.
 *          Decoded by pmovii and copied by MovCopy (instruct.c), so it
 *          counts toward mov_daught and follows movii's copy-mutation,
 *          flaw and protection rules. No draws.
 *          Sham: movii, which ignores dx.
 *   rndD   dx = the high 32 bits of the next experiment-stream value
 *          (experiment.c, X4), as a signed register value; the flags are
 *          set from it as not0 does. One draw.
 *          Sham: the same draw, then dx = 0.
 *
 * Active only when the opcode map names them (experiment.c). Their map
 * entries use the registers "ab" (movix, like movii) and "d" (rndD).
 */

#include "license.h"
#include "tierra.h"
#include "globals.h"

void movix(void)
{   MovCopy(1, ce->c.c->re[3] & (int32_t)((1u << InstBitNum) - 1));
}

/*
 * prndD - decode the destination register of rndD: dec1d without its
 *         mnemonic switch, which takes a leading 'r' for ret
 */
void prndD(void)
{   int32_t tval;

    is.iip = 1;
#ifdef SHADOW
    if (ce->c.d->idf.H)
        tval = tadd32(ce->c.c->re[NUMREG + ce->c.d->re[0]], flaw());
    else
#endif /* SHADOW */
    {   if (ce->c.d->idf.De)  /* using destination toggle registers */
            tval = tadd32(flaw(), ce->c.c->cf.De.i);
        else    /* using fixed destination registers provided by opcode.map */
            tval = tadd32(flaw(), ce->c.d->re[0]);
    }
    is.dreg = &(ce->c.c->re[mo(tval, NUMREG)]);
}

void rndD(void)
{   *(is.dreg) = (int32_t)(uint32_t)(ExpDraw() >> 32);
    DoMods();
    DoFlags();
}

void rndDsham(void)
{   (void)ExpDraw();
    *(is.dreg) = 0;
    DoMods();
    DoFlags();
}
