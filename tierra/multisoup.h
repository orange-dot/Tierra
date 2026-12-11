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
 *
 * Model 7b, Ray's network instructions: a soup is node I + 1; the node map
 * of soup I is I itself, then its linked soups in index order. What a
 * creature senses (getipp, tpings/tpingr) is the state the soup published
 * at the last barrier; surf sends the whole cell through the mailboxes.
 */
#ifndef MULTISOUP_H
#define MULTISOUP_H

#include <pthread.h>
#include <stdint.h>

#define MS_MAGIC 0x354d5354u     /* "TSM5": with the tournament */
#define MS_MAXSOUPS 16
#define MS_BOX 65536             /* bytes of migrants per mailbox and epoch */
#define MS_AGSEEDS 8             /* agora-seed lines at most */
#define MS_AGMAX 1024            /* agora entries at most */
#define MS_AGPUB 65536           /* bytes of promotions a soup and epoch */

/* the agora (agora.c, docs/agora-sketch.md): the run's parameters */
typedef struct
{   uint32_t size;               /* slots of the block; 0: no agora */
    uint32_t entries, promote, halflife, floor;  /* floor 0: size/(4N) */
    uint32_t sham;               /* AD10: the block stays empty */
    uint32_t nseed;              /* agora-seed genotypes, entered at start */
    char seed[MS_AGSEEDS][32];
} MsAgora;

/* a soup's agora publication of one epoch (docs/agora-sketch.md, 7) */
typedef struct
{   uint32_t every;              /* epochs a round; 0: no tournament */
    uint32_t top, copies;        /* the winner's genotypes, cells of each */
    uint32_t sham;               /* everything but the reseed (control) */
} MsTourney;

typedef struct
{   uint64_t tasks;              /* tasks credited in the round */
    uint64_t uses[MS_MAXSOUPS];  /* uses of each soup's entries, once per
                                    cell, entry and epoch */
} MsTnPub;

typedef struct
{   uint32_t nuses;              /* entries the uses are of, table order */
    uint32_t uses[MS_AGMAX];     /* this soup's uses of each entry */
    uint32_t count;              /* promotions */
    uint32_t used;               /* bytes of them in data */
    uint8_t data[MS_AGPUB];      /* per promotion: u32 size, u32 hash, the
                                    code */
} MsAgPub;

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

/* what a creature can sense of a soup (model 7b): written at the boundary
 * of epoch e into slot e & 1, read during epoch e + 1 from that slot, so
 * that no soup can change what another reads within an epoch */
typedef struct
{   uint64_t inst;
    uint32_t epoch;
    int32_t ncells;
    uint32_t budget;
    int32_t fecundavg;
    int32_t ageavg;
    int32_t soupsize;
    int32_t stop;                /* a client asked this soup to stop */
} MsPub;

typedef struct
{   uint32_t magic;
    uint32_t nsoups;
    uint32_t epochs;             /* epochs in the run */
    uint32_t seed;               /* run seed; each soup mixes in its index */
    uint32_t budget[MS_MAXSOUPS];    /* instructions per epoch */
    uint32_t migrate[MS_MAXSOUPS];   /* 1 in N daughters emigrates; 0 never */
    uint8_t netdivide[MS_MAXSOUPS];  /* divide takes a node address (7b) */
    uint8_t link[MS_MAXSOUPS][MS_MAXSOUPS];  /* link[a][b]: a sends to b */
    int64_t woffset[MS_MAXSOUPS];    /* WorldOffset for the soup, if set */
    uint8_t setwoffset[MS_MAXSOUPS]; /* 1: woffset replaces the si value */
    MsAgora agora;
    uint64_t aghash[MS_MAXSOUPS][2]; /* each soup's agora hash, by parity */
    MsAgPub agpub[MS_MAXSOUPS][2];   /* each soup's publication, by parity */
    MsTourney tourney;
    MsTnPub tnpub[MS_MAXSOUPS][2];   /* each soup's round, by parity */
    pthread_barrier_t barrier;
    MsState state[MS_MAXSOUPS];
    MsPub pub[MS_MAXSOUPS][2];
    MsBox box[MS_MAXSOUPS][MS_MAXSOUPS][2];  /* [from][to][parity] */
    MsBox top[MS_MAXSOUPS][2];       /* each soup's top genotypes at a
                                        round, as migrants, by parity */
} MsShm;

/* agora.c: the update after the barrier, from every soup's publication */
extern void AgoraUpdate (const MsAgPub *const pub[], uint32_t n,
    uint32_t barrier);

#endif /* MULTISOUP_H */
