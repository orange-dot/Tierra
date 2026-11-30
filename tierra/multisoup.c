/* multisoup.c - one soup of a multi-soup run (Phase 7, model 7a)
 *
 * Started by tierra-multi with --soup=I --shm=NAME (multisoup.h). Without
 * these, every function here does nothing and draws no random number, so a
 * single soup runs exactly as before.
 *
 * - The seed of soup I comes from the run seed and I.
 * - The run is a number of epochs. In each, the soup runs its instruction
 *   budget (to the end of the slice that reaches it) and waits at the
 *   barrier; an empty soup ends its epoch at once. The "alive" parameter is
 *   not used.
 * - Island model: when a daughter becomes independent (divide, mode 2),
 *   with probability 1 / migrate[I] it emigrates to a linked soup chosen
 *   with this soup's RNG. Its memory is copied into the mailbox and the
 *   cell is reaped, as V6.02 did with an ejected daughter.
 * - After each barrier, the immigrants of the epoch are inserted in a fixed
 *   order, first by source soup and then in the order they were sent, each
 *   where this soup's RNG chooses; if the soup is full the reaper makes
 *   room, as for an inoculation.
 */

#include "license.h"
#include "tierra.h"
#include "globals.h"
#include "multisoup.h"

#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

static MsShm *shm;
static int32_t me = -1;
static char shmname[256];
static uint32_t epoch;
static uint64_t epoch_end;
static bool done;

static uint64_t instexe(void)
{   return (uint64_t)InstExe.m * 1000000u + (uint64_t)InstExe.i;
}

/*
 * MsArgs - take --soup=I and --shm=NAME out of the command line
 */
void MsArgs(int *argc, char *argv[])
{   int i, j;

    for (i = j = 1; i < *argc; i++)
        if (!strncmp(argv[i], "--soup=", 7))
            me = (int32_t)atoi(argv[i] + 7);
        else if (!strncmp(argv[i], "--shm=", 6))
            tsnprintf(shmname, sizeof shmname, "%s", argv[i] + 6);
        else
            argv[j++] = argv[i];
    argv[j] = nullptr;
    *argc = j;
}

/*
 * MsStart - attach to the run's shared memory; 0 on success or when this
 *           is not a multi-soup run
 */
int MsStart(void)
{   int fd;
    void *p;

    if (me < 0 && !shmname[0])
        return 0;
    if (me < 0 || !shmname[0])
    {   tfprintf(stderr, "tierra: --soup and --shm go together\n");
        return -1;
    }
    if ((fd = shm_open(shmname, O_RDWR, 0)) < 0)
    {   tfprintf(stderr, "tierra: cannot open %s: %s\n", shmname,
            strerror(errno));
        return -1;
    }
    p = mmap(nullptr, sizeof(MsShm), PROT_READ | PROT_WRITE, MAP_SHARED, fd,
        0);
    close(fd);
    if (p == MAP_FAILED)
    {   tfprintf(stderr, "tierra: cannot map %s\n", shmname);
        return -1;
    }
    shm = p;
    if (shm->magic != MS_MAGIC || (uint32_t)me >= shm->nsoups)
    {   tfprintf(stderr, "tierra: %s is not a run with soup %d\n", shmname,
            me);
        munmap(p, sizeof(MsShm));
        shm = nullptr;
        return -1;
    }
    epoch = 0;
    epoch_end = shm->budget[me];
    shm->state[me].budget = shm->budget[me];
    return 0;
}

bool MsOn(void)
{   return shm != nullptr;
}

bool MsDone(void)
{   return done;
}

/*
 * MsSeed - the seed of this soup: the run seed mixed with the soup index
 */
void MsSeed(int32_t *seed)
{   uint32_t s;

    if (!shm)
        return;
    s = shm->seed * 2654435761u ^ ((uint32_t)me * 40503u + 0x9e3779b9u);
    s &= 0x7fffffffu;
    *seed = s ? (int32_t)s : 1;
}

/* copy n slots of the soup from a, wrapping at its end */
static void soup_copy(uint8_t *to, int32_t a, int32_t n)
{   int32_t i;

    for (i = 0; i < n; i++)
        to[i] = soup[ad(a + i)];
}

/*
 * MsEmigrate - at divide, mode 2: does daughter nc leave the soup? If so
 *              its memory is in the mailbox (or lost if the mailbox is
 *              full) and the caller reaps the cell
 */
bool MsEmigrate(Pcells nc)
{   uint32_t n = 0, k, to = 0, need;
    uint32_t nb[MS_MAXSOUPS];
    MsBox *b;

    if (!shm || !shm->migrate[me])
        return false;
    if (tlrand() % shm->migrate[me])
        return false;
    for (k = 0; k < shm->nsoups; k++)
        if (k != (uint32_t)me && shm->link[me][k])
            nb[n++] = k;
    if (!n)
        return false;
    to = nb[n > 1 ? tlrand() % n : 0];
    b = &shm->box[me][to][epoch & 1];
    need = 12 + (uint32_t)nc->mm.s;
    shm->state[me].emigrants++;
    if (nc->mm.s <= 0 || b->used + need > MS_BOX)
    {   b->lost++;
        shm->state[me].lost++;
        return true;
    }
    {   uint8_t *p = b->data + b->used;

        memcpy(p, &(uint32_t){ (uint32_t)nc->mm.s }, 4);
        memcpy(p + 4, &(uint32_t){ (uint32_t)nc->d.mg.p }, 4);
        memcpy(p + 8, &(uint32_t){ (uint32_t)nc->d.mg.s }, 4);
        soup_copy(p + 12, nc->mm.p, nc->mm.s);
    }
    b->used += need;
    b->count++;
    return true;
}

/* insert one immigrant where this soup's RNG chooses */
static void immigrate(const uint8_t *g, uint32_t size, Mem mg, uint32_t from)
{   float rrpi = 1.0f;
    int32_t tmin = NumCellsMin, sad;
    Pcells cp;

    if (!size || size > (uint32_t)SoupSize)
        return;
    sad = (int32_t)(tlrand() % SoupSize);
    NumCellsMin = 0;
    /* the widest tolerance MemAlloc takes: near sad, wherever it fits */
    while (!(cp = Inject((FpInst)g, (int32_t)size, mg, sad, SoupSize - 1, 0,
        &rrpi, 1, from)))
        if (reaper(1, -1, REAP_SOUP_FULL))
            break;
    NumCellsMin = tmin;
    if (cp)
    {   cp->d.birthtime = (int32_t)tietime(NULL);   /* as for a daughter */
        shm->state[me].immigrants++;
    }
}

static void boundary(void)
{   uint32_t p = epoch & 1, from;
    MsState *st = &shm->state[me];

    st->inst = instexe();
    st->ncells = NumCells;
    st->avgsize = AverageSize;
    pthread_barrier_wait(&shm->barrier);
    for (from = 0; from < shm->nsoups; from++)
    {   MsBox *b = &shm->box[from][me][p];
        uint32_t off = 0, k;

        for (k = 0; k < b->count && off + 12 <= b->used; k++)
        {   uint32_t size, mp, ms;
            Mem mg;

            memcpy(&size, b->data + off, 4);
            memcpy(&mp, b->data + off + 4, 4);
            memcpy(&ms, b->data + off + 8, 4);
            if (off + 12 + size > b->used)
                break;
            mg.p = (int32_t)mp;
            mg.s = (int32_t)ms;
            immigrate(b->data + off + 12, size, mg, from);
            off += 12 + size;
        }
        b->used = b->count = 0;
    }
    epoch++;
    st->epoch = epoch;
    if (epoch >= shm->epochs)
    {   done = true;
        st->done = 1;
    }
    epoch_end = instexe() + shm->budget[me];
}

/*
 * MsTick - called by life() before every slice: end the epoch when its
 *          budget is spent (or the soup is empty)
 */
void MsTick(void)
{   if (!shm || done)
        return;
    if (instexe() < epoch_end && NumCells)
        return;
    boundary();
}
