/* model.h - what tierra-gui knows about a run (Phase 5)
 *
 * The GUI never computes anything about the run itself: everything comes
 * from observer frames (docs/observer.md), either live from a simulator's
 * socket or from a recording made with tierra-observe --record.
 *
 * Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
 * all of it, under the terms of the Tierra license in tierra/license.h.
 */
#ifndef TG_MODEL_H
#define TG_MODEL_H

#include <gio/gio.h>
#include <stdint.h>

typedef struct
{   uint32_t size;
    char label[4];
} TgKey;

typedef struct
{   uint64_t inst;
    uint32_t ngeno;
    TgKey *dict;                 /* the frame's genotype dictionary */
    uint32_t nslots;
    uint32_t *slots;             /* 0 free; 1 + dict index; bit 31 daughter */
} TgSoupMap;

typedef struct
{   uint32_t addr, size, daddr, dsize, gsize;
    char label[4];
    uint32_t ncpu, inst, birth, fecundity;
} TgCell;

typedef struct
{   uint32_t size;
    char label[4];
    uint32_t pop, mem, origin_m, origin_i, psize;
    char plabel[4];
    uint32_t maxpop;
} TgGeno;

typedef struct
{   uint64_t inst;
    double generations;
    uint32_t ncells, ngeno, nsizes, speed, ratemut, ratemovmut, rateflaw,
        ageavg, avgsize;
    double avgpop, fecundavg, repinsteff;
    uint32_t births, deaths, maxpop, maxgenpop_size;
    char maxgenpop_label[4];
    uint32_t maxmem, maxgenmem_size;
    char maxgenmem_label[4];
    uint32_t numgendg, genebnker;
} TgStats;

typedef struct
{   TgKey key;
    uint32_t n;
    uint8_t *ops;
} TgGenome;

/* one point of the population history: population by size */
typedef struct
{   uint64_t inst;
    uint32_t nsize;              /* sizes 0 .. nsize - 1 */
    uint32_t *pop;
} TgPopSample;

/* multi-soup: the migrants this soup mailed to and received from each */
#define TG_MAXSOUPS 16
typedef struct
{   uint32_t nsoups, self, epoch;
    uint64_t sent[TG_MAXSOUPS], recvd[TG_MAXSOUPS];
} TgMigration;

/* one point of the history of the statistics, for a common time axis */
typedef struct
{   uint64_t inst;
    uint32_t ncells, avgsize, ngeno;
} TgHistPoint;

/* world W and ecology E (docs/ecology-sketch.md, section 14) */
#define TG_NTASK 9
extern const char *const tg_task_names[TG_NTASK];

typedef struct
{   uint32_t eco;                /* bit 0 E on, 1 colonies, 2 artifacts,
                                    3 task pools */
    uint64_t phase, period, offset;
    uint32_t bits, rewarded, ncells;
    uint32_t tasks[TG_NTASK];    /* live cells credited with each task */
    uint32_t colonies, members, artifacts, artmem;
    uint32_t cpus[4];            /* cells with 1, 2, 3, 4 or more CPUs */
    uint32_t pools[TG_NTASK];    /* task pools (bit 3), thousandths of a
                                    full bonus */
} TgWorld;

typedef struct
{   uint32_t slot, addr, size, daddr, dsize;
    uint16_t done, merit;        /* own tasks; those that count (colony) */
    uint32_t colony, founder;    /* colony serial (0 none), founder slot */
    uint32_t ncpu, ip;           /* ip: index of the first in TgEMap.ips */
} TgECell;

typedef struct
{   uint32_t slot, addr, size, serial, uses;
    uint64_t laid, lastuse;
    uint32_t lsize;
    char label[4];
    uint32_t aid, origin;        /* an agora entry (aid not 0, step A4):
                                    its number and origin soup */
} TgArtifact;

typedef struct
{   uint64_t inst;
    uint32_t ncells;
    TgECell *cells;              /* in slicer-queue order */
    uint32_t nips;
    uint32_t *ips;
    uint32_t nart;
    TgArtifact *arts;
    uint64_t work;               /* the simulator's work units (ExpWork) */
} TgEMap;

/* an artifact's record and code (ARTIFACT frames, ecology E) */
typedef struct
{   TgArtifact rec;
    uint32_t hash;               /* FNV-1a 32 of the code when laid */
    uint32_t royalties, shields; /* the layer's gains (ED29) */
    uint32_t layer;              /* the living layer's slot + 1, or 0 */
    uint32_t n;
    uint8_t *ops;
} TgArtCode;

/* ecology E: a transfer by take (EVENTS frames, live), with the GUI's
 * monotonic time when it arrived */
enum { TG_TAKE_CELL, TG_TAKE_ART, TG_TAKE_DEAD };
typedef struct
{   uint32_t src, dst;           /* soup addresses */
    uint32_t n;                  /* instructions copied */
    uint8_t cls;                 /* TG_TAKE_* */
    bool sham;
    gint64 at;
} TgTransfer;
#define TG_TRANSFER_US 2000000   /* shown this long after arriving */

/* ecology E: a trial by try (EVENTS frames, live) */
typedef struct
{   uint32_t cell;               /* the trying cell's address */
    uint32_t entry;              /* the code tried */
    uint32_t steps;
    uint16_t mask;               /* the tasks the code offered */
    bool sham;
    gint64 at;
} TgTrial;
#define TG_TRIAL_US 1000000      /* the flash at the cell */
#define TG_TRIALS_US 10000000    /* kept this long, for the Trials tile */

/* opcodes of a stretch of the soup (SOUP frames) */
typedef struct
{   uint64_t inst;
    uint32_t addr, n;
    uint8_t *ops;
} TgSoupCode;

/* one point of the task history (WORLD frames) */
typedef struct
{   uint64_t inst;
    uint32_t ncells, rewarded;
    uint32_t tasks[TG_NTASK];
} TgTaskPoint;

/* the agora of a multi-soup run (AGORA frames, docs/agora-sketch.md) */
typedef struct
{   uint32_t aid, origin, place, size, hash, epoch;
    uint64_t u;                  /* uses by the other soups, decayed */
    uint32_t uses;               /* this soup's, in the current epoch */
    uint64_t usesum;             /* this soup's, in the run */
    uint32_t slot;               /* its record's slot + 1, 0 none */
} TgAgEntry;

typedef struct
{   uint32_t size, entries, promote, halflife, floor, sham;
    uint32_t nsoups, self, barrier, base;
    uint32_t promo, dup, big, full, evict, compact;
    uint64_t u[TG_MAXSOUPS];     /* per soup: its entries' u */
    uint32_t share[TG_MAXSOUPS], used[TG_MAXSOUPS];
    uint32_t n;
    TgAgEntry *ent;
} TgAgora;

/* the latest state of each kind, as of one instant of the run */
typedef struct
{   uint64_t inst;
    TgSoupMap *map;
    TgCell *cells;
    uint32_t ncells;
    TgGeno *genos;
    uint32_t ngenos;
    TgStats *stats;
    TgMigration *mig;            /* multi-soup runs only */
    TgWorld *world;              /* world W runs only */
    TgEMap *emap;                /* world W runs only */
    TgSoupCode *code;            /* the stretch last asked for, if any */
    TgAgora *agora;              /* multi-soup runs with an agora */
} TgView;

typedef struct TgModel TgModel;

typedef enum
{   TG_CHANGED_FRAME = 1,        /* a new snapshot of some kind */
    TG_CHANGED_GENOME = 2,       /* a genome arrived */
    TG_CHANGED_STATE = 4,        /* connected, paused, ended ... */
    TG_CHANGED_VARS = 8,         /* a parameter value arrived */
    TG_CHANGED_ERROR = 16,       /* the simulator refused a command */
    TG_CHANGED_ROUND = 32,       /* live: every request of a round answered */
} TgChange;

typedef void (*TgNotify)(TgModel *m, unsigned changes, void *data);

TgModel *tg_model_new(TgNotify notify, void *data);
void tg_model_free(TgModel *m);

/* sources: a recording, or a live simulator */
bool tg_model_open_recording(TgModel *m, const char *path, GError **err);
/* a finished run: its genebank directory (*.gen read with arg, and
 * tierra.log); arg is the path of the arg program */
bool tg_model_open_genebank(TgModel *m, const char *dir, const char *arg,
    GError **err);
bool tg_model_is_genebank(const TgModel *m);
bool tg_model_connect(TgModel *m, const char *socket_path, GError **err);
char *tg_model_find_socket(void);     /* the only socket, or nullptr */
void tg_model_disconnect(TgModel *m);

/* live commands; ignored for a recording */
void tg_model_pause(TgModel *m);
void tg_model_resume(TgModel *m);
void tg_model_step(TgModel *m, uint64_t n);
void tg_model_request_genome(TgModel *m, uint32_t size, const char *label);
/* the opcodes of n slots from addr (the zoomed soup map) */
void tg_model_request_soup(TgModel *m, uint32_t addr, uint32_t n);
void tg_model_save(TgModel *m);
void tg_model_quit(TgModel *m);  /* save and end the run */
void tg_model_set_var(TgModel *m, const char *line);  /* "Name = value" */
void tg_model_query_var(TgModel *m, const char *name);
const char *tg_model_var(const TgModel *m, const char *name);
const char *tg_model_last_error(const TgModel *m);

/* state */
bool tg_model_is_live(const TgModel *m);
bool tg_model_is_paused(const TgModel *m);
bool tg_model_has_ended(const TgModel *m);
const char *tg_model_source(const TgModel *m);
uint32_t tg_model_soup_size(const TgModel *m);
uint32_t tg_model_ram(const TgModel *m, uint32_t *base);   /* step A7 */
const char *tg_model_mnemonic(const TgModel *m, uint8_t op);
double tg_model_rate(const TgModel *m);   /* live: million instr/s */

/* replay: instants are the snapshot times of the recording, in order */
uint32_t tg_model_ninstants(const TgModel *m);
uint64_t tg_model_instant(const TgModel *m, uint32_t i);
void tg_model_seek(TgModel *m, uint32_t i);  /* live follows the end */
uint32_t tg_model_position(const TgModel *m);

/* the current view and history */
const TgView *tg_model_view(const TgModel *m);
uint32_t tg_model_npop(const TgModel *m);
const TgPopSample *tg_model_pop(const TgModel *m, uint32_t i);
const TgGenome *tg_model_genome(const TgModel *m, uint32_t size,
    const char *label);

/* ecology E: ask for the artifact in a cell record slot; the answer, if
 * it is for that slot; whether the slot held no artifact (ERROR 2) */
void tg_model_request_artifact(TgModel *m, uint32_t slot);
const TgArtCode *tg_model_artifact(const TgModel *m, uint32_t slot);
bool tg_model_artifact_missing(const TgModel *m, uint32_t slot);

/* ecology E, live: the transfers of the last TG_TRANSFER_US (the model
 * subscribes to the events once an EMAP frame arrives) */
const TgTransfer *tg_model_transfers(const TgModel *m, uint32_t *n);
/* ecology E, live: the trials of the last TG_TRIALS_US, oldest first */
const TgTrial *tg_model_trials(const TgModel *m, uint32_t *n);

/* a genome the simulator no longer has in memory (ERROR 2) */
bool tg_model_genome_missing(const TgModel *m, uint32_t size,
    const char *label);

/* live: a soup map every n-th round (rounds are 10 a second); the
 * statistics, cells and genotypes come every round */
void tg_model_set_map_every(TgModel *m, uint32_t n);

/* manual rounds (multi-soup: the GUI starts the rounds of every soup
 * together); tg_model_round_busy is true while replies are awaited */
void tg_model_set_manual(TgModel *m, bool manual);
void tg_model_round(TgModel *m);
bool tg_model_round_busy(const TgModel *m);
void tg_model_round_abandon(TgModel *m);   /* replies that never came */

/* multi-soup: ask for migration counts each round; the statistics history */
void tg_model_set_multi(TgModel *m, bool multi);
uint32_t tg_model_nhist(const TgModel *m);
const TgHistPoint *tg_model_hist(const TgModel *m, uint32_t i);

/* world W: the task history, one point per WORLD frame */
uint32_t tg_model_ntask(const TgModel *m);
const TgTaskPoint *tg_model_task(const TgModel *m, uint32_t i);

#endif /* TG_MODEL_H */
