/* multisoup.h - the shared memory of a multi-soup run (Phase 7)
 *
 * Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
 * all of it, under the terms of the Tierra license in tierra/license.h.
 *
 * tierra-multi creates one POSIX shared memory segment per run and starts
 * one tierra process per soup (P7-1). Each process attaches with
 * --soup=I --shm=NAME. The segment holds the run's configuration, the epoch
 * barrier, the state each soup publishes at an epoch boundary, and one
 * mailbox per ordered pair of soups and epoch parity.
 *
 * Epochs (P7-3): a soup runs its instruction budget, finishes the slice it
 * is in, and waits at the barrier. During epoch e a soup writes its
 * emigrants into box[self][to][e & 1]; after the barrier of epoch e every
 * soup reads box[from][self][e & 1] for from = 0, 1, ... in order, and
 * empties it. Nobody writes that parity again before the next barrier, so
 * one barrier per epoch is enough.
 */
#ifndef MULTISOUP_H
#define MULTISOUP_H

#include <pthread.h>
#include <stdint.h>

#define MS_MAGIC 0x314d5354u     /* "TSM1" */
#define MS_MAXSOUPS 16
#define MS_BOX 65536             /* bytes of migrants per mailbox and epoch */

typedef struct
{   uint32_t used;               /* bytes of data in use */
    uint32_t count;              /* migrants */
    uint32_t lost;               /* migrants that did not fit */
    uint8_t data[MS_BOX];        /* per migrant: u32 size, then the genome */
} MsBox;

/* what a soup publishes at each epoch boundary */
typedef struct
{   uint64_t inst;               /* instructions executed */
    uint32_t epoch;              /* epochs completed */
    int32_t ncells;
    int32_t avgsize;
    uint32_t budget;
    uint64_t emigrants, immigrants, lost;
    int32_t done;                /* 1: finished all epochs */
} MsState;

typedef struct
{   uint32_t magic;
    uint32_t nsoups;
    uint32_t epochs;             /* epochs in the run */
    uint32_t seed;               /* run seed; each soup mixes in its index */
    uint32_t budget[MS_MAXSOUPS];    /* instructions per epoch */
    uint32_t migrate[MS_MAXSOUPS];   /* 1 in N daughters emigrates; 0 never */
    uint8_t link[MS_MAXSOUPS][MS_MAXSOUPS];  /* link[a][b]: a sends to b */
    pthread_barrier_t barrier;
    MsState state[MS_MAXSOUPS];
    MsBox box[MS_MAXSOUPS][MS_MAXSOUPS][2];  /* [from][to][parity] */
} MsShm;

#endif /* MULTISOUP_H */
