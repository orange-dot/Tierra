/* @(#)operator.c 1.8 2/13/95 */
/* operator.c 30-3-98 genetic operator functions for the Tierra Simulator */
/* Tierra Simulator V5.0: Copyright (c) 1991 - 1998 */
/* Tom Ray & Virtual Life */
/* MemProf labels: #2300, in use: none 2300 */
/* FEError labels: #23XX, in use: none */

#include "license.h"
#include "tierra.h"
#include "globals.h"

Pcells NextSliceQueue (Pcells  oc);
Pcells MoveSliceQueue (Pcells  oc, int32_t  n);
Pcells RandomCell (Pcells  cp);
Pcells RandomFecundCell (Pcells  cp);
void MutationOps (void);
Pcells FindRandCellOfSize (Pcells  cp, int32_t  size, int32_t  tol);
void CrossoverInstSamSiz (void);
void CopyCode (HpInst  dest, HpInst  source, int32_t  size);
HpInst AssembleDaught (int32_t  NumFrag, int32_t  Adr1, int32_t  Siz1,
    int32_t  Adr2, int32_t  Siz2, int32_t  Adr3, int32_t  Siz3);
void InsertionInst (void);
void DeletionInst (void);
void CrossoverInst (void);
int32_t SharedGenOps (int32_t  NumFrag, int32_t  Adr1, int32_t  Siz1,
    int32_t  Adr2, int32_t  Siz2, int32_t  Adr3, int32_t  Siz3);
int32_t IsNop (HpInst  inst);
int32_t CountSegments (int32_t  Adr, int32_t  Siz);
int32_t FindStartSegN (int32_t  Adr, int32_t  Siz, int32_t  SegN);
int32_t FindEndSegN (int32_t  Adr, int32_t  Siz, int32_t  SegN);
void DeletionSeg (void);
void InsertionSeg (void);
void CrossoverSeg (void);

#ifdef COMMENTS

/*************************

Genetic operations at the moment of birth:

    Operators that don't change the size DONE - verified

        Mutations: MutationOps() DONE - verified

            bit flip: mut_site() DONE - verified

            random replacement: mut_site() DONE - verified

        Crossover (same size): CrossoverInstSamSiz() DONE - verified

    Operators that change the size:

        Performed at Segment boundaries: DONE - verified

            Crossover (different size): CrossoverSeg() DONE - verified

            Insertion: InsertionSeg() DONE - verified

            Deletion: DeletionSeg() DONE - verified

        Performed at instruct boundaries: DONE - verified

            Crossover (different size): CrossoverInst() DONE - verified

            Insertion: InsertionInst() DONE - verified

            Deletion: DeletionInst() DONE - verified

        For size changing operations:
        Crossover and Deletion, both by segment and instruction,
        can be accomplished by first identifying two code segments
        that will be joined.  A common function can be used to
        join the segments.  Insertion differs in that three segments
        will be joined.  Steps:

        1) Identify the code segments to be included in the daughter
        2) Allocate an instruction array the size of the daughter
           to be assembled
        3) Copy the code segments into the instruction array.
        4) If the daughter to be assembled is the same size as the
           present daughter, copy the code segments into the
           daughter space and quit, otherwise:
        5) Free the daughter cell memory, and randomize that code.
        6) Allocate a new daughter cell of the required size.
        7) Copy the code from the instruction array to the daughter cell.
        8) Free the instruction array.

*************************

To select the donor for a crossover operation (ideas):

    Random parent

    Random parent with non-zero fecundity

    Parent with the highest fecundity
        within a fecundity class,
        the creature to most recently achieve that fecundity

*************************/

#endif /* COMMENTS */

/*
 * n a m e
 *
 * Called from instruct.c: divide()
 *
 * Returns:
 */
void GeneticOps(void)
{   MutationOps();
    CrossoverInstSamSiz();
    CrossoverInst();
    InsertionInst();
    DeletionInst();
    CrossoverSeg();
    InsertionSeg();
    DeletionSeg();
}

/*
 * Pcells NextSliceQueue(Pcells  oc)
 *
 * Pcells  oc    - is a pointer to the cell from whose point of view
 * we will select the next cell.
 *
 * Returns: pointer to the next cell structure in the slicer queue
 */
Pcells NextSliceQueue(Pcells oc)
{   return &cells[oc->q.n_time.a][oc->q.n_time.i];
}

/*
 * Pcells MoveSliceQueue(Pcells  oc, int32_t  n)
 *
 * Returns: pointer to cell structure located "n" places beyond the
 * reference cell (oc) in the slicer queue
 */
Pcells MoveSliceQueue(Pcells oc, int32_t n)
{   Pcells tc = oc;

    n %= NumCells;
    for (; n > 0; n--)
        tc = &cells[tc->q.n_time.a][tc->q.n_time.i];
    return tc;
}

/*
 * Pcells RandomCell(Pcells  cp)
 *
 * Returns: pointer to randomly selected cell structure.
 *
 */
Pcells RandomCell(Pcells cp)
{
    return MoveSliceQueue(cp, tlrand() % NumCells);
}

/*
 * n a m e
 *
 * Returns:
 */
Pcells RandomFecundCell(Pcells cp)
{   Pcells tc, start;

    start = tc = RandomCell(cp);
    while (!tc->d.fecundity)
    {   tc = &cells[tc->q.n_time.a][tc->q.n_time.i];
        if (tc == start)
            break;
    }
    return tc;
}

/*
 * n a m e
 *
 * description
 *
 * Returns:
 */
void mutate(void)
{   int32_t i,nclist=0;
    Pcells *clist=NULL;

    i = tlrand() % SoupSize;

    if (AgoraIn(i) || EcoRamIn(i))  /* the agora's block and RAM (A7):
                                       drawn, but not changed */
    {   Instruction keep = soup[i];

        mut_site(soup + i, 0);
        soup[i] = keep;
        return;
    }
    mut_site(soup + i, 0);

   MutBookeep(i,0,&clist,&nclist);
   CellMutBookeep(clist,nclist);
}

/*
 * void mut_site(s, track)
 *
 * MutBitProp proportion of the time, flips a randomly selected bit
 * in the instruction pointed to by the argument 's'.  The remainder
 * of the time, replaces the instruction with another instruction
 * selected at random from the entire instruction set.
 *
 * Returns: void
 */
void mut_site(HpInst s, int32_t track)
{   if (tdrand() < MutBitProp) /* flip bit in instruction */
    {
    s[0] ^= (1 << (tirand() % (int32_t) InstBitNum));
    }
    else /* replace instruction with randomly selected instruction */
    {
    s[0]=(Instruction)(tirand()%(int32_t)InstNum);
    }
}

/*
 * n a m e
 *
 * does a mutation to the daughter of the currently active cell
 *
 * Returns:
 */
void MutationOps(void)
{   int32_t  site, DaughtSize, DaughtGenStart;

    while (GenPerDivMut && !(tlrand() % GenPerDivMut))
    {   TotDivMut++;
        DaughtGenStart = ce->md.p + ce->d.MovOffMin;
        DaughtSize = ce->d.MovOffMax - ce->d.MovOffMin + 1;
        site = DaughtGenStart + (tlrand() % DaughtSize);
        mut_site(soup + ad(site), 0);
    }
}

/*
 * n a m e: Pcells FindRandCellOfSize(Pcells  cp, int32_t  size, int32_t  tol)
 *
 * Returns: pointer to a cell of the requested (genetic memory) size (size),
 * within the requested size tolerance (tol)
 * If a cell of the requested size can not be found, returns NULL
 */
Pcells FindRandCellOfSize(Pcells cp, int32_t size, int32_t tol)
{   Pcells tc, start;

    start = tc = RandomCell(cp);
    while (tc->d.mg.s < size - tol || tc->d.mg.s > size + tol)
    {   tc = &cells[tc->q.n_time.a][tc->q.n_time.i];
        if (tc == start)
            return NULL;
    }
    return tc;
}

void CopyCode(HpInst dest, HpInst source, int32_t size)
{   int32_t  i;

    for (i = 0; i < size; i++)
        *(dest + i) = *(source + i);
}

/*
 * n a m e
 *
 * A crossover operation will be applied to the daughter of the
 * currently active cell
 *
 * Returns:
 */
void CrossoverInstSamSiz(void)
{   int32_t  CrossPoint, DaughtSize, DaughtGenStart, MateGenStart;
    int32_t  MateSize, Siz, Adr1, Adr2;
    Pcells  mp;  /* pointer to mate cell */

    while (GenPerCroInsSamSiz && !(tlrand() % GenPerCroInsSamSiz))
    {   DaughtSize = ce->d.MovOffMax - ce->d.MovOffMin + 1;
        mp = FindRandCellOfSize(ce, DaughtSize, MateSizeEp);
        if (mp == NULL)
            return;
        TotCroInsSamSiz++;

        DaughtGenStart = ce->md.p + ce->d.MovOffMin;
        MateGenStart = mp->mm.p + mp->d.mg.p;
        MateSize = mp->d.mg.s;

        Siz = DaughtSize <= MateSize ? DaughtSize: MateSize;
        if (Siz < 2)    /* V6.02 divided by 0 here (step E7) */
            return;
        CrossPoint = 1 + (tlrand() % (Siz - 1));

        if (2 * CrossPoint > DaughtSize)
        {   Adr1 = DaughtGenStart + CrossPoint;
            Adr2 = MateGenStart + CrossPoint;
            Siz = Siz - CrossPoint;
            CopyCode(soup + Adr1, soup + Adr2, Siz);
        }
        else
        {   Adr1 = DaughtGenStart;
            Adr2 = MateGenStart;
            CopyCode(soup + Adr1, soup + Adr2, CrossPoint);
        }
    }
}

/*
 * n a m e
 *
 *
 * Returns:
 */
HpInst AssembleDaught(int32_t NumFrag, int32_t Adr1, int32_t Siz1, int32_t Adr2, int32_t Siz2,
    int32_t Adr3, int32_t Siz3)
{   int32_t  DaughtSiz;
    HpInst  daught;

    DaughtSiz = Siz1;
    if (NumFrag > 1)
        DaughtSiz += Siz2;
    if (NumFrag > 2)
        DaughtSiz += Siz3;
    daught = (HpInst) thcalloc((uint32_t) DaughtSiz, sizeof(Instruction), 2300);
    CopyCode(daught, soup + Adr1, Siz1);
    if (NumFrag > 1)
        CopyCode(daught + Siz1, soup + Adr2, Siz2);
    if (NumFrag > 2)
        CopyCode(daught + Siz1 + Siz2, soup + Adr3, Siz3);
    return daught;
}

/*
 * Operates on the daughter of the currently active cell
 *
 * Returns: 0 on success, 1 on failure
 */
int32_t SharedGenOps(int32_t NumFrag, int32_t Adr1, int32_t Siz1, int32_t Adr2, int32_t Siz2,
    int32_t Adr3, int32_t Siz3)
{   int32_t  NDaughtGenSize, ODaughtGenStart, ODaughtDataSize, NDaughtCellSize;
    int32_t  GenSpace, ODaughtGenSize, NGenSiz, MovOffMin, MovOffMax;
    int32_t  Thresh, mov_daught;
    HpInst  daught;

    NDaughtGenSize = Siz1 + Siz2 + Siz3;
    ODaughtGenStart = ce->md.p + ce->d.MovOffMin;
    ODaughtGenSize  = ce->d.MovOffMax - ce->d.MovOffMin + 1;
    ODaughtDataSize = ce->md.s - ODaughtGenSize;
    NDaughtCellSize = NDaughtGenSize + ODaughtDataSize;
    Thresh = (int32_t) (NDaughtCellSize * MovPropThrDiv * PLOIDY);
    if ((NDaughtCellSize > MaxMalMult * ce->mm.s) ||
        (NDaughtCellSize < MinCellSize) ||
        (NDaughtGenSize < MinGenMemSiz) ||
        (NDaughtGenSize < Thresh))
        return 1;
    if (MaxCellSize > 0 && NDaughtCellSize > MaxCellSize)
        return 1;   /* ED39: mal below would refuse it and leave the
                       daughter empty */

    /*  2) Allocate an instruction array the size of the daughter
     *     to be assembled
     *  3) Copy the code segments into the instruction array.
     */

    daught = AssembleDaught(NumFrag, Adr1, Siz1, Adr2, Siz2, Adr3, Siz3);

    /*  4) If the daughter to be assembled is the same size as the
     *     present daughter, copy the code segments into the
     *     daughter space and go to step 8
     */

    if (NDaughtGenSize == ODaughtGenSize)
    {   CopyCode(soup + ODaughtGenStart, daught, NDaughtGenSize);
        tfree((void *) daught, NDaughtGenSize * sizeof(Inst), 2300);
        return 0;
    }

    /*  5) Randomize the code of the old daughter cell.
     */

    InitDeadMem(ODaughtGenStart, ODaughtGenSize, DeadMemInit);

    /*  6) If the daughter has changed size, free the daughter cell and
     *     allocate a new daughter cell of the required size.
     */

    if (NDaughtGenSize != ODaughtGenSize)
    {   MovOffMin = ce->d.MovOffMin;
        MovOffMax = ce->d.MovOffMax;
        mov_daught = ce->d.mov_daught;
        NDaughtCellSize = mal(&(ce->md.p), NDaughtCellSize, MalMode);
        ce->d.MovOffMin = MovOffMin;
        ce->d.MovOffMax = MovOffMax;
        ce->d.mov_daught = mov_daught;
    } /* mal() will return zero if second allocation is same size as first */

    /*  7) Copy the code from the instruction array to the daughter cell.
     */

    GenSpace = NDaughtCellSize - ce->d.MovOffMin;
    NGenSiz = NDaughtGenSize < GenSpace ? NDaughtGenSize : GenSpace;
        /* the above because mal may flaw the cell size */

    CopyCode(soup + ce->md.p + ce->d.MovOffMin, daught, NGenSiz);
    ce->d.MovOffMax = ce->d.MovOffMin + NGenSiz - 1;

    /*  8) Free the instruction array.
     */

    tfree((void *) daught, NDaughtGenSize * sizeof(Inst), 2300);
    return 0;
}

/*
 * Decides if it is time to perform InsertionInst,
 * if so, it selects the segments to be joined,
 * and passes them along to SharedGenOps()
 *
 * Returns:
 */
void InsertionInst(void)
{   int32_t  ODaughtGenStart, ODaughtGenSize, Siz1, Siz2, Adr1, Adr2;
    int32_t  Siz3, Adr3, MateGenSize, InsOff;
    int32_t  MateChunkStart, MateChunkSize;
    Pcells  mp;  /* pointer to mate cell */

    /*  0) Decide if it is time to do this operation
     */

    while (GenPerInsIns && !(tlrand() % GenPerInsIns))
    {
    /*  1) Identify the code segments to be included in the daughter
     */

        ODaughtGenStart = ce->md.p + ce->d.MovOffMin;
        ODaughtGenSize  = ce->d.MovOffMax - ce->d.MovOffMin + 1;
        InsOff = tlrand() % (ODaughtGenSize + 1);

        mp = RandomCell(ce);
        MateGenSize  = mp->d.mg.s;
        MateChunkSize = 1 + tlrand() % MateGenSize;
        MateChunkStart = 1 + tlrand() % (MateGenSize - MateChunkSize + 1);

        if (!InsOff || InsOff == ODaughtGenSize)
        {   if (!InsOff)
            {   Adr1 = MateChunkStart;
                Siz1 = MateChunkSize;
                Adr2 = ODaughtGenStart;
                Siz2 = ODaughtGenSize;
            }
            else
            {   Adr1 = ODaughtGenStart;
                Siz1 = ODaughtGenSize;
                Adr2 = MateChunkStart;
                Siz2 = MateChunkSize;
            }
            if (SharedGenOps(2, Adr1, Siz1, Adr2, Siz2, 0, 0))
                return;
        }
        else
        {   Adr1 = ODaughtGenStart;
            Siz1 = InsOff;
            Adr2 = MateChunkStart;
            Siz2 = MateChunkSize;
            Adr3 = ODaughtGenStart + Siz1;
            Siz3 = ODaughtGenSize - Siz1;
            if (SharedGenOps(3, Adr1, Siz1, Adr2, Siz2, Adr3, Siz3))
                return;
        }
        TotInsIns++;
    }
}

/*
 * Decides if it is time to perform DeletionInst,
 * if so, it selects the segments to be joined,
 * and passes them along to SharedGenOps()
 * The deletion operator will delete up to 1/2 of the genome
 *
 * Returns:
 */
void DeletionInst(void)
{   int32_t  ODaughtGenStart, ODaughtGenSize, Siz1, Siz2, Adr1, Adr2;
    int32_t  DelSiz, DelOff;

    /*  0) Decide if it is time to do this operation
     */

    while (GenPerDelIns && !(tlrand() % GenPerDelIns))
    {
    /*  1) Identify the code segments to be included in the daughter
     */

        ODaughtGenStart = ce->md.p + ce->d.MovOffMin;
        ODaughtGenSize  = ce->d.MovOffMax - ce->d.MovOffMin + 1;
        if (ODaughtGenSize < 2)     /* V6.02 divided by 0 here: a divide
                                       with an empty daughter block, as
                                       after a mal that failed (step E7) */
            return;
        DelSiz = 1 + (tlrand() % (ODaughtGenSize / 2));
        DelOff = tlrand() % (ODaughtGenSize - DelSiz + 1);

        Adr1 = ODaughtGenStart;
        Siz1 = DelOff;
        Adr2 = ODaughtGenStart + DelOff + DelSiz;
        Siz2 = ODaughtGenSize - (DelOff + DelSiz);;

        if (!SharedGenOps(2, Adr1, Siz1, Adr2, Siz2, 0, 0))
            TotDelIns++;
    }
}

/*
 * Decides if it is time to perform CrossoverInst,
 * if so, it selects the segments to be joined,
 * and passes them along to SharedGenOps()
 *
 * Returns:
 */
void CrossoverInst(void)
{   int32_t  ODaughtGenStart, ODaughtGenSize, Siz1, Siz2, Adr1, Adr2;
    int32_t  DCrossPoint, MCrossPoint, MateGenStart, MateSize;
    Pcells  mp;  /* pointer to mate cell */

    /*  0) Decide if it is time to do this operation
     */

    while (GenPerCroIns && !(tlrand() % GenPerCroIns))
    {
    /*  1) Identify the code segments to be included in the daughter
     */

        ODaughtGenStart = ce->md.p + ce->d.MovOffMin;
        ODaughtGenSize  = ce->d.MovOffMax - ce->d.MovOffMin + 1;
        if (ODaughtGenSize < 2)     /* V6.02 divided by 0 here (step E7) */
            return;
        DCrossPoint = 1 + (tlrand() % (ODaughtGenSize - 1));

        mp = RandomCell(ce);
        MateGenStart = mp->mm.p + mp->d.mg.p;
        MateSize = mp->d.mg.s;
        if (MateSize < 2)
            return;
        MCrossPoint = 1 + (tlrand() % (MateSize - 1));

        if (2 * DCrossPoint > ODaughtGenSize)
        {   Adr1 = ODaughtGenStart;
            Siz1 = DCrossPoint;
            Adr2 = MateGenStart + MCrossPoint;
            Siz2 = MateSize - MCrossPoint;
        }
        else
        {   Adr1 = MateGenStart;
            Siz1 = MCrossPoint;
            Adr2 = ODaughtGenStart + DCrossPoint;
            Siz2 = ODaughtGenSize - DCrossPoint;
        }

        if (!SharedGenOps(2, Adr1, Siz1, Adr2, Siz2, 0, 0))
            TotCroIns++;
    }
}

/*
 * n a m e
 *
 * description
 *
 * Returns:
 */
int32_t IsNop(HpInst inst)
{   if (*inst == Nop0 || *inst == Nop1)
        return 1;
    return 0;
}

/*
 * int32_t CountSegments(int32_t  Adr, int32_t  Siz)
 *
 * counts the number of segments in cell tc
 * segments are rather arbitrarily defined as being
 * bounded by Nop0 and Nop1.  Therefore, the sequence:
 * inc Nop0 inc
 * has two segments
 * int32_t  Adr - is the offset into the soup where the "cell" begins
 *             this should be the start of the genetic data
 * int32_t  Siz - is the size in bytes of the genetic part of the "cell"
 *
 * Returns: the number of segments
 */
int32_t CountSegments(int32_t Adr, int32_t Siz)
{   int32_t    i, NumSegs = 0, IsTempl = 1, stop;
    HpInst  site;

    stop  = Adr + Siz;
    for (i = Adr; i < stop; i++)
    {   site = soup + i;
        if (IsTempl)
        {   if (!IsNop(site))
            {   IsTempl = 0;
            }
        }
        else
        {   if (IsNop(site))
            {   IsTempl = 1;
                NumSegs++;
            }
        }
    }
    site = soup + stop - 1;
    if (!IsNop(site))
        NumSegs++;
    return NumSegs;
}

/*
 * int32_t FindStartSegN(int32_t  Adr, int32_t  Siz, int32_t  SegN)
 *
 * int32_t  Adr - is the offset into the soup where the "cell" begins
 *             this should be the start of the genetic data
 * int32_t  Siz - is the size in bytes of the genetic part of the "cell"
 * int32_t  SegN - is the count of the segment to be located.  The first
 *              segment in the "cell" is counted as #1.
 *
 * Returns: offset into soup of the start of segment N of cell tc
 * includes the starting template, if there is one
 */
int32_t FindStartSegN(int32_t Adr, int32_t Siz, int32_t SegN)
{   int32_t    NumSegs = 1, IsTempl = 1, stop;
    HpInst  site;

    if (SegN == 1)
        return Adr;
    stop  = Adr + Siz;
    for (; Adr < stop; Adr++)
    {   Adr = ad(Adr);
        site = soup + Adr;
        if (IsTempl)
        {   if (!IsNop(site))
            {   IsTempl = 0;
            }
        }
        else
        {   if (IsNop(site))
            {   IsTempl = 1;
                NumSegs++;
            }
        }
        if (NumSegs == SegN)
            break;
    }
    return Adr;
}

/*
 * int32_t FindEndSegN(int32_t  Adr, int32_t  Siz, int32_t  SegN)
 *
 * int32_t  Adr - is the offset into the soup where the "cell" begins
 *             this should be the start of the genetic data
 * int32_t  Siz - is the size in bytes of the genetic part of the "cell"
 * int32_t  SegN - is the count of the segment to be located.  The first
 *              segment in the "cell" is counted as #1.
 *
 * Returns: offset into soup of the end of segment N of the "cell"
 * not including the terminating template
 */
int32_t FindEndSegN(int32_t Adr, int32_t Siz, int32_t SegN)
{   int32_t    NumSegs = 1, IsTempl = 1, stop;
    HpInst  site;

    stop  = Adr + Siz;
    for (; Adr < stop; Adr++)
    {   site = soup + Adr;
        if (IsTempl)
        {   if (!IsNop(site))
            {   IsTempl = 0;
            }
        }
        else
        {   if (IsNop(site))
            {   IsTempl = 1;
                NumSegs++;
            }
        }
        if (NumSegs == SegN + 1)
            break;
    }
    return Adr;
}

/*
 * Decides if it is time to perform DeletionSeg,
 * if so, it selects the segments to be joined,
 * and passes them along to SharedGenOps()
 * The deletion operator will delete up to 1/2 of the
 * segments in the genome
 *
 * Conventions:
 * DelOffSeg = the number of the first segment that will be deleted.
 *             the first segment in the code is counted as segment #1.
 *             The deletion will remove the template preceeding the start
 *             segment (if there is one), but not the template following
 *             the last deleted segment.
 * DelNumSeg = The number of segments to be deleted.
 *
 * Returns:
 */
void DeletionSeg(void)
{   int32_t  ODaughtGenStart, ODaughtGenSize, Siz1, Siz2, Adr1, Adr2;
    int32_t  DelSiz, DelOff, ODaughtNumSegs;
    int32_t  DelNumSeg, DelOffSeg, ODaughtGenEnd;

    /*  0) Decide if it is time to do this operation
     */

    while (GenPerDelSeg && !(tlrand() % GenPerDelSeg))
    {
    /*  1) Identify the code segments to be included in the daughter
     */

        ODaughtGenStart = ce->md.p + ce->d.MovOffMin;
        ODaughtGenSize  = ce->d.MovOffMax - ce->d.MovOffMin + 1;
        ODaughtGenEnd   = ce->md.p + ce->d.MovOffMax + 1;
        ODaughtNumSegs  = CountSegments(ODaughtGenStart, ODaughtGenSize);
        if (ODaughtNumSegs < 2)
            return;
        DelNumSeg = 1 + tlrand() % (ODaughtNumSegs / 2);
        DelOffSeg = 1 + tlrand() % (ODaughtNumSegs - DelNumSeg + 1);
        DelOff = FindStartSegN(ODaughtGenStart, ODaughtGenSize, DelOffSeg);
        DelSiz = FindEndSegN(ODaughtGenStart, ODaughtGenSize,
            DelOffSeg + DelNumSeg - 1) - DelOff;

        if (DelOffSeg == 1 || DelOffSeg + DelNumSeg > ODaughtNumSegs)
        {   if (DelOffSeg == 1)
            {   Adr1 = DelOff + DelSiz;
                Siz1 = ODaughtGenEnd - Adr1;
            }
            else
            {   Adr1 = ODaughtGenStart;
                Siz1 = DelOff - ODaughtGenStart;
            }

            if (SharedGenOps(1, Adr1, Siz1, 0, 0, 0, 0))
                return;
        }
        else
        {   Adr1 = ODaughtGenStart;
            Siz1 = DelOff - ODaughtGenStart;
            Adr2 = DelOff + DelSiz;
            Siz2 = ODaughtGenEnd - Adr2;

            if (SharedGenOps(2, Adr1, Siz1, Adr2, Siz2, 0, 0))
                return;
        }
        TotDelSeg++;
    }
}

/*
 * Decides if it is time to perform InsertionSeg,
 * if so, it selects the segments to be joined,
 * and passes them along to SharedGenOps()
 *
 * Returns:
 */
void InsertionSeg(void)
{   int32_t  ODaughtGenStart, ODaughtGenSize, Siz1, Siz2, Siz3, Adr1, Adr2, Adr3;
    int32_t  MateGenStart, MChunkNumSegs;
    int32_t  ODaughtNumSegs, DCrossSeg, MateGenSize, MateNumSegs, MChunkStartSeg;
    int32_t  MateChunkStart, MateChunkSize, DCrossOff;
    Pcells  mp;  /* pointer to mate cell */

    /*  0) Decide if it is time to do this operation
     */

    while (GenPerInsSeg && !(tlrand() % GenPerInsSeg))
    {
    /*  1) Identify the code segments to be included in the daughter
     */

        ODaughtGenStart = ce->md.p + ce->d.MovOffMin;
        ODaughtGenSize  = ce->d.MovOffMax - ce->d.MovOffMin + 1;
        ODaughtNumSegs = CountSegments(ODaughtGenStart, ODaughtGenSize);
        if (!ODaughtNumSegs)
            return;
        DCrossSeg = 1 + (tlrand() % (ODaughtNumSegs + 1));

        mp = RandomCell(ce);
        MateGenStart = mp->mm.p + mp->d.mg.p;
        MateGenSize  = mp->d.mg.s;
        MateNumSegs = CountSegments(MateGenStart, MateGenSize);
        if (!MateNumSegs)
            return;
        MChunkNumSegs  = 1 + (tlrand() % MateNumSegs);
        MChunkStartSeg = 1 + tlrand() % (MateNumSegs - MChunkNumSegs + 1);
        MateChunkStart =
            FindStartSegN(MateGenStart, MateGenSize, MChunkStartSeg);
        MateChunkSize = FindEndSegN(MateGenStart, MateGenSize,
            MChunkStartSeg + MChunkNumSegs) - MateChunkStart;

        if (DCrossSeg == 1 || DCrossSeg == (ODaughtNumSegs + 1))
        {   if (DCrossSeg == 1)
            {   Adr1 = MateChunkStart;
                Siz1 = MateChunkSize;
                Adr2 = ODaughtGenStart;
                Siz2 = ODaughtGenSize;
            }
            else
            {   Adr1 = ODaughtGenStart;
                Siz1 = ODaughtGenSize;
                Adr2 = MateChunkStart;
                Siz2 = MateChunkSize;
            }
            if (SharedGenOps(2, Adr1, Siz1, Adr2, Siz2, 0, 0))
                return;
        }
        else
        {   DCrossOff =
                FindEndSegN(ODaughtGenStart, ODaughtGenSize, DCrossSeg);
            Adr1 = ODaughtGenStart;
            Siz1 = DCrossOff - Adr1;
            Adr2 = MateChunkStart;
            Siz2 = MateChunkSize;
            Adr3 = DCrossOff;
            Siz3 = ODaughtGenStart + ODaughtGenSize - Adr3;
            if (SharedGenOps(3, Adr1, Siz1, Adr2, Siz2, Adr3, Siz3))
                return;
        }
        TotInsSeg++;
    }
}

/*
 * Decides if it is time to perform CrossoverSeg,
 * if so, it selects the segments to be joined,
 * and passes them along to SharedGenOps()
 *
 * Returns:
 */
void CrossoverSeg(void)
{   int32_t  ODaughtGenStart, ODaughtGenSize, ODaughtNumSegs;
    int32_t  Siz1, Siz2, Adr1, Adr2;
    int32_t  MateGenStart, DCrossSeg;
    int32_t  MCrossSeg, MateNumSegs, MateGenSize;
    Pcells  mp;  /* pointer to mate cell */

    /*  0) Decide if it is time to do this operation
     */

    while (GenPerCroSeg && !(tlrand() % GenPerCroSeg))
    {
    /*  1) Identify the code segments to be included in the daughter
     */

        ODaughtGenStart = ce->md.p + ce->d.MovOffMin;
        ODaughtGenSize  = ce->d.MovOffMax - ce->d.MovOffMin + 1;
        ODaughtNumSegs = CountSegments(ODaughtGenStart, ODaughtGenSize);
        if (ODaughtNumSegs < 2)
            return;
        DCrossSeg = 2 + (tlrand() % (ODaughtNumSegs - 1));
        /* DCrossSeg marks the point at the beginning of segment N */
        /* acceptable cross points are segments 2 thru N */

        mp = RandomCell(ce);
        MateGenStart = mp->mm.p + mp->d.mg.p;
        MateGenSize  = mp->d.mg.s;
        MateNumSegs = CountSegments(MateGenStart, MateGenSize);
        if (MateNumSegs < 2)
            return;
        MCrossSeg = 2 + (tlrand() % (MateNumSegs - 1));

        if (2 * DCrossSeg > ODaughtNumSegs) /* use left chunk of daughter */
        {   Adr1 = ODaughtGenStart;
            Siz1 = FindEndSegN(ODaughtGenStart, ODaughtGenSize, DCrossSeg)
                - Adr1;
            Adr2 = FindStartSegN(MateGenStart, MateGenSize, MCrossSeg);
            Siz2 = MateGenStart + MateGenSize - Adr2;
        }
        else  /* use right chunk of daughter */
        {   Adr1 = MateGenStart;
            Siz1 = FindEndSegN(MateGenStart, MateGenSize, MCrossSeg)
                - Adr1;
            Adr2 = FindStartSegN(ODaughtGenStart, ODaughtGenSize, DCrossSeg);
            Siz2 = ODaughtGenStart + ODaughtGenSize - Adr2;
        }

        if (!SharedGenOps(2, Adr1, Siz1, Adr2, Siz2, 0, 0))
            TotCroSeg++;
    }
}
