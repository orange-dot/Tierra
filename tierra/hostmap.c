/* hostmap.c - the owner of every soup slot (Phase 3b, step 2)
 *
 * WhoIs needs the cell that owns a soup address outside the current cell.
 * FindHost finds it by walking the slicer queue from ce and testing each
 * cell's adult memory (mm), then its daughter memory (md). This map gives
 * the same answer in one lookup.
 *
 * hmap[slot] is HM_FREE, or the index of the owning cell times 2, plus 1
 * for daughter memory. Only cells in the slicer queue own slots here,
 * because FindHost sees only those. Cell memory never overlaps, so the
 * owner is unique and the order of the walk does not matter. A region is
 * marked only up to SoupSize, as FindHost does not wrap either.
 *
 * Each cell's marks are kept in hmark[], with whether it is in the slicer
 * queue. HostMapSync(cell) takes back the cell's old marks and sets its
 * current ones; it is called wherever a cell's mm or md changes or the
 * cell enters or leaves the slicer queue. With HOSTCHECK (meson
 * -Dhostcheck=true) every answer is compared with FindHost's.
 */

#include "license.h"
#include "tierra.h"
#include "globals.h"

#define HM_FREE (-1)

typedef struct
{   Mem mm;        /* the adult memory marked for this cell */
    Mem md;        /* the daughter memory marked for this cell */
    bool inq;      /* the cell is in the slicer queue */
} HostMark;

static int32_t *hmap;          /* SoupSize entries */
static int32_t hmapsize;
static HostMark *hmark;        /* one per cell, by cell index */
static int32_t hmarkn;

static int32_t cellidx(Pcells cp)
{   return (int32_t)cp->q.htis.a * CelArSiz + (int32_t)cp->q.htis.i;
}

static void hm_grow(void)
{   int32_t n = NumCelAr * CelArSiz;

    if (n > hmarkn)
    {   hmark = (HostMark *) trecalloc(hmark, (uint32_t)n * sizeof(HostMark),
            (uint32_t)hmarkn * sizeof(HostMark), 1950);
        hmarkn = n;
    }
}

static void hm_alloc(void)
{   int32_t i;

    if (hmapsize != SoupSize)
    {   if (hmap)
            tfree(hmap, hmapsize * (int32_t)sizeof(int32_t), 1951);
        hmap = (int32_t *) tcalloc((uint32_t)SoupSize, sizeof(int32_t), 1951);
        hmapsize = SoupSize;
    }
    for (i = 0; i < hmapsize; i++)
        hmap[i] = HM_FREE;
    hm_grow();
}

/* set the slots of region m to code, or take back those that hold code */
static void hm_mark(Mem m, int32_t code, bool set)
{   int32_t a, e;

    if (m.s <= 0)
        return;
    a = m.p < 0 ? 0 : m.p;
    e = m.p + m.s;
    if (e > hmapsize)
        e = hmapsize;
    for (; a < e; a++)
        if (set)
            hmap[a] = code;
        else if (hmap[a] == code)
            hmap[a] = HM_FREE;
}

/*
 * HostMapSync - bring the marks of cell cp up to date with its mm, md and
 *               queue membership
 */
void HostMapSync(Pcells cp)
{   int32_t k;
    HostMark *m;
    Mem none = { 0, 0 };

    if (!hmap)
        hm_alloc();
    hm_grow();
    k = cellidx(cp);
    m = &hmark[k];
    hm_mark(m->mm, 2 * k, false);
    hm_mark(m->md, 2 * k + 1, false);
    m->mm = m->md = none;
    if (m->inq)
    {   m->mm = cp->mm;
        if (cp->md.s)
            m->md = cp->md;
        hm_mark(m->mm, 2 * k, true);
        hm_mark(m->md, 2 * k + 1, true);
    }
}

/*
 * HostMapQueue - cell cp entered (inq) or left the slicer queue
 */
void HostMapQueue(Pcells cp, bool inq)
{   if (!hmap)
        hm_alloc();
    hm_grow();
    hmark[cellidx(cp)].inq = inq;
    HostMapSync(cp);
}

/*
 * HostMapRebuild - build the map again from the slicer queue (after the
 *                  cells were loaded from a checkpoint)
 */
void HostMapRebuild(void)
{   Pcells cp;

    hm_alloc();
    memset(hmark, 0, (size_t)hmarkn * sizeof(HostMark));
    if (!ce || !NumCells)
        return;
    cp = ce;
    do
    {   hmark[cellidx(cp)].inq = true;
        HostMapSync(cp);
        cp = &cells[cp->q.n_time.a][cp->q.n_time.i];
    }
    while (cp != ce);
}

/*
 * HostMapFree - drop the map (with the cells, FreeDynMem)
 */
void HostMapFree(void)
{   if (hmap)
        tfree(hmap, hmapsize * (int32_t)sizeof(int32_t), 1951);
    if (hmark)
        tfree(hmark, hmarkn * (int32_t)sizeof(HostMark), 1950);
    hmap = nullptr;
    hmark = nullptr;
    hmapsize = hmarkn = 0;
}

/*
 * HostMapFind - FindHost by lookup: the cell that owns soupaddr, with
 *               hosttype 1 (adult memory) or 2 (daughter memory); ce with
 *               hosttype 0 for free memory
 */
Pcells HostMapFind(int32_t soupaddr, int32_t *hosttype)
{   Pcells cp;
    int32_t code;

    if (!hmap || soupaddr < 0 || soupaddr >= hmapsize)
        return FindHost(soupaddr, hosttype);
    code = hmap[soupaddr];
    if (code == HM_FREE)
    {   *hosttype = 0;
        cp = ce;
    }
    else
    {   *hosttype = (code & 1) ? 2 : 1;
        cp = &cells[(code >> 1) / CelArSiz][(code >> 1) % CelArSiz];
    }
#ifdef HOSTCHECK
    {   int32_t t;
        Pcells f = FindHost(soupaddr, &t);

        if (f != cp || t != *hosttype)
        {   tsnprintf((char *)(&(Fbuf[0])), TARRAYSIZE(Fbuf),
                "Tierra host map: address %d, map %d, scan %d",
                soupaddr, *hosttype, t);
            FEError(-1460, EXIT, NOWRITE, (char *)(&(Fbuf[0])));
        }
    }
#endif /* HOSTCHECK */
    return cp;
}
