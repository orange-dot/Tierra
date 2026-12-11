/* model.c - observer frames, live or recorded, for tierra-gui (Phase 5)
 *
 * Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
 * all of it, under the terms of the Tierra license in tierra/license.h.
 */

#include "model.h"
#include "observer_proto.h"

#include <gio/gunixsocketaddress.h>
#include <glib/gstdio.h>
#include <stdio.h>
#include <string.h>

#define ROUND_MS 100             /* at most 10 rounds a second (plan) */

/* a frame of a recording: where its chunks are in the mapped file */
typedef struct
{   uint32_t kind;
    uint64_t inst;
    uint32_t len;
    GArray *chunks;              /* of Chunk */
} RecFrame;

typedef struct
{   size_t off;                  /* of the chunk's data in the file */
    uint32_t at, len;            /* place in the frame payload */
} Chunk;

struct TgModel
{   TgNotify notify;
    void *data;
    char *source;
    uint32_t soupsize;
    uint32_t rambase, ramsize;   /* RAM (step A7), from HELLO; 0 without */
    GPtrArray *mnem;             /* of char*, by opcode */

    /* genebank directory */
    bool genebank;

    /* recording */
    GMappedFile *file;
    GPtrArray *frames;           /* of RecFrame*, file order */
    GArray *instants;            /* of uint64_t, sorted, unique */
    uint32_t pos;

    /* live */
    GSocket *sock;
    GSource *src;
    bool paused, ended;
    uint32_t reqid, pending;
    guint timer;
    uint32_t cur_id, cur_kind, cur_len;
    uint64_t cur_inst;
    uint8_t *cur;
    double rate;
    uint64_t rate_inst;
    gint64 rate_time;

    /* what is shown */
    TgView view;
    GArray *pop;                 /* of TgPopSample */
    GHashTable *genomes;         /* "size:label" -> TgGenome* */
    GHashTable *vars;            /* parameter name -> value, from VALUE */
    bool multi;                  /* ask for migration counts too */
    bool manual;                 /* rounds started by the GUI */
    uint32_t map_every, rounds;  /* a soup map every map_every rounds */
    GHashTable *genreq;          /* request id -> "size:label" asked */
    GHashTable *missing;         /* "size:label" the simulator lacks */
    TgArtCode *art;              /* the artifact last asked for */
    uint32_t artreq, artslot;    /* its request id and slot */
    bool artmissing;             /* the slot held no artifact */
    GArray *hist;                /* of TgHistPoint */
    GArray *taskhist;            /* of TgTaskPoint */
    int world;                   /* live: -1 unknown, 0 off, 1 on */
    int agora;                   /* live, multi: -1 unknown, 0 off, 1 on */
    bool events;                 /* live: subscribed to EVENTS */
    GArray *transfers;           /* of TgTransfer, oldest first */
    GArray *trials;              /* of TgTrial, oldest first */
    char *last_error;
};

const char *const tg_task_names[TG_NTASK] = { "NOT", "NAND", "AND",
    "ORN", "OR", "ANDN", "NOR", "XOR", "EQU" };

/* ---- decoding frame payloads; short payloads give nothing ---- */

static void lbl(char out[4], const uint8_t *p)
{   memcpy(out, p, 3);
    out[3] = 0;
}

/* WORLD: nullptr if short or world W is off */
static TgWorld *dec_world(const uint8_t *p, uint32_t n)
{   TgWorld *w;
    int t;

    if (n < 112 || !obs_get32(p))
        return nullptr;
    w = g_new0(TgWorld, 1);
    w->eco = obs_get32(p + 4);
    w->phase = obs_get64(p + 8);
    w->period = obs_get64(p + 16);
    w->offset = obs_get64(p + 24);
    w->bits = obs_get32(p + 32);
    w->rewarded = obs_get32(p + 36);
    w->ncells = obs_get32(p + 40);
    for (t = 0; t < TG_NTASK; t++)
        w->tasks[t] = obs_get32(p + 44 + 4 * t);
    w->colonies = obs_get32(p + 80);
    w->members = obs_get32(p + 84);
    w->artifacts = obs_get32(p + 88);
    w->artmem = obs_get32(p + 92);
    for (t = 0; t < 4; t++)
        w->cpus[t] = obs_get32(p + 96 + 4 * t);
    if ((w->eco & 8u) && n >= 112 + 4 * TG_NTASK)
        for (t = 0; t < TG_NTASK; t++)
            w->pools[t] = obs_get32(p + 112 + 4 * t);
    else
        w->eco &= ~8u;
    return w;
}

/* AGORA: nullptr if short or there is no agora */
static TgAgora *dec_agora(const uint8_t *p, uint32_t n)
{   TgAgora *a;
    uint32_t k, off, ns, ne;

    if (n < 68 || !obs_get32(p) || (ns = obs_get32(p + 28)) > TG_MAXSOUPS ||
        n < 68 + 16 * ns + 4)
        return nullptr;
    off = 68 + 16 * ns;
    ne = obs_get32(p + off);
    if ((n - off - 4) / 48 < ne)
        return nullptr;
    a = g_new0(TgAgora, 1);
    a->size = obs_get32(p + 4);
    a->entries = obs_get32(p + 8);
    a->promote = obs_get32(p + 12);
    a->halflife = obs_get32(p + 16);
    a->floor = obs_get32(p + 20);
    a->sham = obs_get32(p + 24);
    a->nsoups = ns;
    a->self = obs_get32(p + 32);
    a->barrier = obs_get32(p + 36);
    a->base = obs_get32(p + 40);
    a->promo = obs_get32(p + 44);
    a->dup = obs_get32(p + 48);
    a->big = obs_get32(p + 52);
    a->full = obs_get32(p + 56);
    a->evict = obs_get32(p + 60);
    a->compact = obs_get32(p + 64);
    for (k = 0; k < ns; k++)
    {   a->u[k] = obs_get64(p + 68 + 16 * k);
        a->share[k] = obs_get32(p + 76 + 16 * k);
        a->used[k] = obs_get32(p + 80 + 16 * k);
    }
    a->n = ne;
    a->ent = g_new0(TgAgEntry, ne ? ne : 1);
    for (k = 0, off += 4; k < ne; k++, off += 48)
    {   TgAgEntry *e = &a->ent[k];

        e->aid = obs_get32(p + off);
        e->origin = obs_get32(p + off + 4);
        e->place = obs_get32(p + off + 8);
        e->size = obs_get32(p + off + 12);
        e->hash = obs_get32(p + off + 16);
        e->epoch = obs_get32(p + off + 20);
        e->u = obs_get64(p + off + 24);
        e->uses = obs_get32(p + off + 32);
        e->usesum = obs_get64(p + off + 36);
        e->slot = obs_get32(p + off + 44);
    }
    return a;
}

static void free_agora(TgAgora *a)
{   if (a)
    {   g_free(a->ent);
        g_free(a);
    }
}

static void free_emap(TgEMap *e)
{   if (e)
    {   g_free(e->cells);
        g_free(e->ips);
        g_free(e->arts);
        g_free(e);
    }
}

/* EMAP: nullptr if short, malformed or world W is off */
static TgEMap *dec_emap(const uint8_t *p, uint32_t n, uint64_t inst)
{   uint32_t nc, na, i, k, off = 8, nip = 0;
    TgEMap *e;
    GArray *ips;

    if (n < 12 || !obs_get32(p) || (nc = obs_get32(p + 4)) > (n - 8) / 36)
        return nullptr;
    e = g_new0(TgEMap, 1);
    e->inst = inst;
    e->ncells = nc;
    e->cells = g_new0(TgECell, nc ? nc : 1);
    ips = g_array_new(false, false, sizeof(uint32_t));
    for (i = 0; i < nc; i++)
    {   TgECell *c = &e->cells[i];

        if (off + 36 > n)
            goto bad;
        c->slot = obs_get32(p + off);
        c->addr = obs_get32(p + off + 4);
        c->size = obs_get32(p + off + 8);
        c->daddr = obs_get32(p + off + 12);
        c->dsize = obs_get32(p + off + 16);
        c->done = obs_get16(p + off + 20);
        c->merit = obs_get16(p + off + 22);
        c->colony = obs_get32(p + off + 24);
        c->founder = obs_get32(p + off + 28);
        c->ncpu = obs_get16(p + off + 32);
        off += 36;
        if (c->ncpu > (n - off) / 4)
            goto bad;
        c->ip = nip;
        for (k = 0; k < c->ncpu; k++, off += 4, nip++)
        {   uint32_t ip = obs_get32(p + off);
            g_array_append_val(ips, ip);
        }
    }
    if (off + 4 > n || (na = obs_get32(p + off)) > (n - off - 4) / 44)
        goto bad;
    off += 4;
    e->nart = na;
    e->arts = g_new0(TgArtifact, na ? na : 1);
    for (i = 0; i < na; i++, off += 44)
    {   TgArtifact *a = &e->arts[i];

        a->slot = obs_get32(p + off);
        a->addr = obs_get32(p + off + 4);
        a->size = obs_get32(p + off + 8);
        a->serial = obs_get32(p + off + 12);
        a->uses = obs_get32(p + off + 16);
        a->laid = obs_get64(p + off + 20);
        a->lastuse = obs_get64(p + off + 28);
        a->lsize = obs_get32(p + off + 36);
        lbl(a->label, p + off + 40);
    }
    if (off + 8 <= n)
        e->work = obs_get64(p + off);
    off += 8;
    /* the agora's records (step A4), after the artifacts in the same
     * array, each marked with its aid and origin */
    if (off + 4 <= n && (k = obs_get32(p + off)) &&
        k <= (n - off - 4) / 52)
    {   e->arts = g_renew(TgArtifact, e->arts, na + k);
        memset(e->arts + na, 0, sizeof *e->arts * k);
        for (i = 0, off += 4; i < k; i++, off += 52)
        {   TgArtifact *a = &e->arts[na + i];

            a->slot = obs_get32(p + off);
            a->addr = obs_get32(p + off + 4);
            a->size = obs_get32(p + off + 8);
            a->serial = obs_get32(p + off + 12);
            a->uses = obs_get32(p + off + 16);
            a->aid = obs_get32(p + off + 44);
            a->origin = obs_get32(p + off + 48);
        }
        e->nart = na + k;
    }
    e->nips = nip;
    e->ips = (uint32_t *)g_array_free(ips, false);
    return e;
bad:
    g_array_unref(ips);
    free_emap(e);
    return nullptr;
}

static void free_code(TgSoupCode *c)
{   if (c)
    {   g_free(c->ops);
        g_free(c);
    }
}

static TgSoupCode *dec_code(const uint8_t *p, uint32_t n, uint64_t inst)
{   TgSoupCode *c;

    if (n < 8 || obs_get32(p + 4) > n - 8)
        return nullptr;
    c = g_new0(TgSoupCode, 1);
    c->inst = inst;
    c->addr = obs_get32(p);
    c->n = obs_get32(p + 4);
    c->ops = g_memdup2(p + 8, c->n ? c->n : 1);
    return c;
}

/* a point of the task history from a WORLD frame */
static void add_task(TgModel *m, uint64_t inst, const TgWorld *w)
{   TgTaskPoint t = { .inst = inst, .ncells = w->ncells,
        .rewarded = w->rewarded };

    memcpy(t.tasks, w->tasks, sizeof t.tasks);
    g_array_append_val(m->taskhist, t);
}

static void free_map(TgSoupMap *m)
{   if (m)
    {   g_free(m->dict);
        g_free(m->slots);
        g_free(m);
    }
}

static TgSoupMap *dec_map(const uint8_t *p, uint32_t n, uint64_t inst)
{   TgSoupMap *m;
    uint32_t ng, ns, i;

    if (n < 4 || (ng = obs_get32(p)) > (n - 4) / 8 ||
        n < 8 + 8u * ng || (ns = obs_get32(p + 4 + 8u * ng)) >
        (n - 8 - 8u * ng) / 4)
        return nullptr;
    m = g_new0(TgSoupMap, 1);
    m->inst = inst;
    m->ngeno = ng;
    m->dict = g_new0(TgKey, ng ? ng : 1);
    for (i = 0; i < ng; i++)
    {   m->dict[i].size = obs_get32(p + 4 + 8 * i);
        lbl(m->dict[i].label, p + 8 + 8 * i);
    }
    p += 8 + 8u * ng;
    m->nslots = ns;
    m->slots = g_new(uint32_t, ns ? ns : 1);
    for (i = 0; i < ns; i++)
        m->slots[i] = obs_get32(p + 4 * i);
    return m;
}

static TgCell *dec_cells(const uint8_t *p, uint32_t n, uint32_t *count)
{   uint32_t c, i;
    TgCell *v;

    if (n < 4 || (c = obs_get32(p)) > (n - 4) / 40)
        return nullptr;
    v = g_new0(TgCell, c ? c : 1);
    for (i = 0, p += 4; i < c; i++, p += 40)
    {   v[i].addr = obs_get32(p);
        v[i].size = obs_get32(p + 4);
        v[i].daddr = obs_get32(p + 8);
        v[i].dsize = obs_get32(p + 12);
        v[i].gsize = obs_get32(p + 16);
        lbl(v[i].label, p + 20);
        v[i].ncpu = obs_get32(p + 24);
        v[i].inst = obs_get32(p + 28);
        v[i].birth = obs_get32(p + 32);
        v[i].fecundity = obs_get32(p + 36);
    }
    *count = c;
    return v;
}

static TgGeno *dec_genos(const uint8_t *p, uint32_t n, uint32_t *count)
{   uint32_t c, i;
    TgGeno *v;

    if (n < 4 || (c = obs_get32(p)) > (n - 4) / 36)
        return nullptr;
    v = g_new0(TgGeno, c ? c : 1);
    for (i = 0, p += 4; i < c; i++, p += 36)
    {   v[i].size = obs_get32(p);
        lbl(v[i].label, p + 4);
        v[i].pop = obs_get32(p + 8);
        v[i].mem = obs_get32(p + 12);
        v[i].origin_m = obs_get32(p + 16);
        v[i].origin_i = obs_get32(p + 20);
        v[i].psize = obs_get32(p + 24);
        lbl(v[i].plabel, p + 28);
        v[i].maxpop = obs_get32(p + 32);
    }
    *count = c;
    return v;
}

static double dbl(const uint8_t *p)
{   uint64_t v = obs_get64(p);
    double d;

    memcpy(&d, &v, sizeof d);
    return d;
}

static TgStats *dec_stats(const uint8_t *p, uint32_t n)
{   TgStats *s;

    if (n < 116)
        return nullptr;
    s = g_new0(TgStats, 1);
    s->inst = obs_get64(p);
    s->generations = dbl(p + 8);
    s->ncells = obs_get32(p + 16);
    s->ngeno = obs_get32(p + 20);
    s->nsizes = obs_get32(p + 24);
    s->speed = obs_get32(p + 28);
    s->ratemut = obs_get32(p + 32);
    s->ratemovmut = obs_get32(p + 36);
    s->rateflaw = obs_get32(p + 40);
    s->ageavg = obs_get32(p + 44);
    s->avgsize = obs_get32(p + 48);
    s->avgpop = dbl(p + 52);
    s->fecundavg = dbl(p + 60);
    s->repinsteff = dbl(p + 68);
    s->births = obs_get32(p + 76);
    s->deaths = obs_get32(p + 80);
    s->maxpop = obs_get32(p + 84);
    s->maxgenpop_size = obs_get32(p + 88);
    lbl(s->maxgenpop_label, p + 92);
    s->maxmem = obs_get32(p + 96);
    s->maxgenmem_size = obs_get32(p + 100);
    lbl(s->maxgenmem_label, p + 104);
    s->numgendg = obs_get32(p + 108);
    s->genebnker = obs_get32(p + 112);
    return s;
}

static char *genome_key(uint32_t size, const char *label)
{   return g_strdup_printf("%u:%.3s", size, label);
}

static void free_genome(void *g)
{   TgGenome *x = g;

    g_free(x->ops);
    g_free(x);
}

static void add_genome(TgModel *m, const uint8_t *p, uint32_t n)
{   TgGenome *g;
    uint32_t c;

    if (n < 12 || (c = obs_get32(p + 8)) > n - 12)
        return;
    g = g_new0(TgGenome, 1);
    g->key.size = obs_get32(p);
    lbl(g->key.label, p + 4);
    g->n = c;
    g->ops = g_memdup2(p + 12, c ? c : 1);
    g_hash_table_replace(m->genomes, genome_key(g->key.size, g->key.label),
        g);
}

/* population by size from a genotype table */
static void add_pop(TgModel *m, uint64_t inst, const TgGeno *g, uint32_t n)
{   TgPopSample s = { .inst = inst };
    uint32_t i;

    for (i = 0; i < n; i++)
        if (g[i].size + 1 > s.nsize)
            s.nsize = g[i].size + 1;
    s.pop = g_new0(uint32_t, s.nsize ? s.nsize : 1);
    for (i = 0; i < n; i++)
        s.pop[g[i].size] += g[i].pop;
    g_array_append_val(m->pop, s);
}

/* put a decoded frame into the view */
static void apply(TgModel *m, uint32_t kind, uint64_t inst, const uint8_t *p,
    uint32_t n)
{   TgView *v = &m->view;
    uint32_t c = 0;

    switch (kind)
    {   case OBS_FRAME_SOUPMAP:
        {   TgSoupMap *x = dec_map(p, n, inst);
            if (x)
            {   free_map(v->map);
                v->map = x;
            }
            break;
        }
        case OBS_FRAME_CELLS:
        {   TgCell *x = dec_cells(p, n, &c);
            if (x)
            {   g_free(v->cells);
                v->cells = x;
                v->ncells = c;
            }
            break;
        }
        case OBS_FRAME_GENOTYPES:
        {   TgGeno *x = dec_genos(p, n, &c);
            if (x)
            {   g_free(v->genos);
                v->genos = x;
                v->ngenos = c;
            }
            break;
        }
        case OBS_FRAME_STATS:
        {   TgStats *x = dec_stats(p, n);
            if (x)
            {   g_free(v->stats);
                v->stats = x;
            }
            break;
        }
        case OBS_FRAME_GENOME:
            add_genome(m, p, n);
            break;
        case OBS_FRAME_WORLD:
            g_clear_pointer(&v->world, g_free);
            v->world = dec_world(p, n);
            break;
        case OBS_FRAME_AGORA:
            g_clear_pointer(&v->agora, free_agora);
            v->agora = dec_agora(p, n);
            break;
        case OBS_FRAME_EMAP:
            g_clear_pointer(&v->emap, free_emap);
            v->emap = dec_emap(p, n, inst);
            break;
        case OBS_FRAME_ARTIFACT:
        {   TgArtCode *x;
            uint32_t k;

            if (n < 64 || (k = obs_get32(p + 60)) > n - 64)
                break;
            x = g_new0(TgArtCode, 1);
            x->rec.slot = obs_get32(p);
            x->rec.addr = obs_get32(p + 4);
            x->rec.size = obs_get32(p + 8);
            x->rec.serial = obs_get32(p + 12);
            x->rec.uses = obs_get32(p + 16);
            x->rec.laid = obs_get64(p + 20);
            x->rec.lastuse = obs_get64(p + 28);
            x->rec.lsize = obs_get32(p + 36);
            lbl(x->rec.label, p + 40);
            x->hash = obs_get32(p + 44);
            x->royalties = obs_get32(p + 48);
            x->shields = obs_get32(p + 52);
            x->layer = obs_get32(p + 56);
            x->n = k;
            x->ops = g_memdup2(p + 64, k ? k : 1);
            if (n >= 72 + k)    /* the agora (step A4) */
            {   x->rec.aid = obs_get32(p + 64 + k);
                x->rec.origin = obs_get32(p + 68 + k);
            }
            if (m->art)
                g_free(m->art->ops);
            g_free(m->art);
            m->art = x;
            break;
        }
        case OBS_FRAME_SOUP:
        {   TgSoupCode *x = dec_code(p, n, inst);
            if (x)
            {   free_code(v->code);
                v->code = x;
            }
            break;
        }
        case OBS_FRAME_MIGRATION:
        {   TgMigration *x;
            uint32_t k, ns;

            if (n < 12 || (ns = obs_get32(p)) > TG_MAXSOUPS ||
                n < 12 + 16 * ns)
                break;
            x = g_new0(TgMigration, 1);
            x->nsoups = ns;
            x->self = obs_get32(p + 4);
            x->epoch = obs_get32(p + 8);
            for (k = 0; k < ns; k++)
            {   x->sent[k] = obs_get64(p + 12 + 16 * k);
                x->recvd[k] = obs_get64(p + 20 + 16 * k);
            }
            g_free(v->mig);
            v->mig = x;
            break;
        }
    }
    if (inst > v->inst)
        v->inst = inst;
}

static void hello(TgModel *m, const uint8_t *p, size_t n)
{   uint32_t k, i;
    size_t off = 24;

    if (n < 24)
        return;
    m->soupsize = obs_get32(p + 4);
    m->paused = obs_get32(p + 8) == OBS_PAUSED;
    k = obs_get32(p + 20);
    g_ptr_array_set_size(m->mnem, 0);
    for (i = 0; i < k && off + 2 <= n; i++)
    {   uint16_t l = obs_get16(p + off);

        if (off + 2 + l > n)
            break;
        g_ptr_array_add(m->mnem, g_strndup((const char *)p + off + 2, l));
        off += 2u + l;
    }
    m->rambase = m->ramsize = 0;    /* RAM (step A7): after the names */
    if (i == k && off + 8 <= n)
    {   m->rambase = obs_get32(p + off);
        m->ramsize = obs_get32(p + off + 4);
    }
}

/* ---- the model ---- */

static void free_view(TgView *v)
{   free_map(v->map);
    g_free(v->cells);
    g_free(v->genos);
    g_free(v->stats);
    g_free(v->mig);
    g_free(v->world);
    free_emap(v->emap);
    free_code(v->code);
    free_agora(v->agora);
    memset(v, 0, sizeof *v);
}

static void free_pop(TgModel *m)
{   uint32_t i;

    for (i = 0; i < m->pop->len; i++)
        g_free(g_array_index(m->pop, TgPopSample, i).pop);
    g_array_set_size(m->pop, 0);
}

static void free_recframe(void *f)
{   RecFrame *x = f;

    g_array_unref(x->chunks);
    g_free(x);
}

TgModel *tg_model_new(TgNotify notify, void *data)
{   TgModel *m = g_new0(TgModel, 1);

    m->notify = notify;
    m->data = data;
    m->mnem = g_ptr_array_new_with_free_func(g_free);
    m->frames = g_ptr_array_new_with_free_func(free_recframe);
    m->instants = g_array_new(false, false, sizeof(uint64_t));
    m->pop = g_array_new(false, false, sizeof(TgPopSample));
    m->genomes = g_hash_table_new_full(g_str_hash, g_str_equal, g_free,
        free_genome);
    m->vars = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, g_free);
    m->hist = g_array_new(false, false, sizeof(TgHistPoint));
    m->taskhist = g_array_new(false, false, sizeof(TgTaskPoint));
    m->world = -1;
    m->agora = -1;
    m->map_every = 3;
    m->genreq = g_hash_table_new_full(g_direct_hash, g_direct_equal, nullptr,
        g_free);
    m->missing = g_hash_table_new_full(g_str_hash, g_str_equal, g_free,
        nullptr);
    m->transfers = g_array_new(false, false, sizeof(TgTransfer));
    m->trials = g_array_new(false, false, sizeof(TgTrial));
    return m;
}

static void reset(TgModel *m)
{   tg_model_disconnect(m);
    if (m->file)
    {   g_mapped_file_unref(m->file);
        m->file = nullptr;
    }
    g_ptr_array_set_size(m->frames, 0);
    g_array_set_size(m->instants, 0);
    g_ptr_array_set_size(m->mnem, 0);
    g_hash_table_remove_all(m->genomes);
    g_hash_table_remove_all(m->vars);
    g_array_set_size(m->hist, 0);
    g_array_set_size(m->taskhist, 0);
    m->world = -1;
    m->agora = -1;
    m->events = false;
    g_array_set_size(m->transfers, 0);
    g_array_set_size(m->trials, 0);
    g_hash_table_remove_all(m->genreq);
    g_hash_table_remove_all(m->missing);
    if (m->art)
        g_free(m->art->ops);
    g_clear_pointer(&m->art, g_free);
    m->artreq = 0;
    m->artmissing = false;
    m->rounds = 0;
    g_clear_pointer(&m->last_error, g_free);
    free_view(&m->view);
    free_pop(m);
    g_clear_pointer(&m->source, g_free);
    m->pos = 0;
    m->genebank = false;
    m->soupsize = 0;
    m->rambase = m->ramsize = 0;
    m->paused = m->ended = false;
    m->rate = 0;
}

void tg_model_free(TgModel *m)
{   reset(m);
    g_array_unref(m->transfers);
    g_array_unref(m->trials);
    g_ptr_array_unref(m->mnem);
    g_ptr_array_unref(m->frames);
    g_array_unref(m->instants);
    g_array_unref(m->pop);
    g_hash_table_unref(m->genomes);
    g_hash_table_unref(m->vars);
    g_array_unref(m->hist);
    g_array_unref(m->taskhist);
    g_hash_table_unref(m->genreq);
    g_hash_table_unref(m->missing);
    g_free(m);
}

/* ---- recordings ---- */

/* the payload of recorded frame f, assembled from its chunks */
static uint8_t *rec_payload(TgModel *m, const RecFrame *f)
{   const uint8_t *base = (const uint8_t *)g_mapped_file_get_contents(m->file);
    uint8_t *p = g_malloc0(f->len ? f->len : 1);
    uint32_t i;

    for (i = 0; i < f->chunks->len; i++)
    {   const Chunk *c = &g_array_index(f->chunks, Chunk, i);
        memcpy(p + c->at, base + c->off, c->len);
    }
    return p;
}

static int cmp_u64(const void *a, const void *b)
{   uint64_t x = *(const uint64_t *)a, y = *(const uint64_t *)b;

    return x < y ? -1 : x > y;
}

bool tg_model_open_recording(TgModel *m, const char *path, GError **err)
{   const uint8_t *p;
    size_t n, off = 0;
    RecFrame *cur = nullptr;
    uint32_t curid = 0, i;
    GMappedFile *f;

    if (!(f = g_mapped_file_new(path, false, err)))
        return false;
    reset(m);
    m->file = f;
    m->source = g_strdup(path);
    p = (const uint8_t *)g_mapped_file_get_contents(f);
    n = g_mapped_file_get_length(f);
    while (off + OBS_HDRSIZE <= n)
    {   uint32_t len = obs_get32(p + off + 8);
        const uint8_t *q = p + off + OBS_HDRSIZE;
        uint16_t t;

        if (off + OBS_HDRSIZE + len > n ||
            !(t = obs_check(p + off, OBS_HDRSIZE + len)))
            break;
        if (t == OBS_HELLO)
            hello(m, q, len);
        else if (t == OBS_FRAME_BEGIN && len >= 28)
        {   cur = g_new0(RecFrame, 1);
            curid = obs_get32(q);
            cur->kind = obs_get32(q + 8);
            cur->inst = obs_get64(q + 12);
            cur->len = obs_get32(q + 24);
            cur->chunks = g_array_new(false, false, sizeof(Chunk));
        }
        else if (t == OBS_FRAME_CHUNK && cur && len >= 8 &&
            obs_get32(q) == curid)
        {   Chunk c = { off + OBS_HDRSIZE + 8, obs_get32(q + 4), len - 8 };

            if (c.at + c.len <= cur->len)
                g_array_append_val(cur->chunks, c);
        }
        else if (t == OBS_FRAME_END && cur && obs_get32(q) == curid)
        {   g_ptr_array_add(m->frames, cur);
            g_array_append_val(m->instants, cur->inst);
            cur = nullptr;
        }
        off += OBS_HDRSIZE + len;
    }
    if (cur)
        free_recframe(cur);
    if (!m->frames->len)
    {   g_set_error(err, G_IO_ERROR, G_IO_ERROR_INVALID_DATA,
            "%s holds no complete observer frame", path);
        reset(m);
        return false;
    }
    /* the instants: unique snapshot times */
    g_array_sort(m->instants, cmp_u64);
    for (i = 1; i < m->instants->len; )
        if (g_array_index(m->instants, uint64_t, i) ==
            g_array_index(m->instants, uint64_t, i - 1))
            g_array_remove_index(m->instants, i);
        else
            i++;
    /* the population history and the genomes: from every frame */
    for (i = 0; i < m->frames->len; i++)
    {   RecFrame *r = g_ptr_array_index(m->frames, i);

        if (r->kind == OBS_FRAME_STATS)
        {   uint8_t *pl = rec_payload(m, r);
            TgStats *st = dec_stats(pl, r->len);

            if (st)
            {   TgHistPoint h = { st->inst, st->ncells, st->avgsize,
                    st->ngeno };
                g_array_append_val(m->hist, h);
                g_free(st);
            }
            g_free(pl);
        }
        if (r->kind == OBS_FRAME_WORLD)
        {   uint8_t *pl = rec_payload(m, r);
            TgWorld *w = dec_world(pl, r->len);

            if (w)
            {   add_task(m, r->inst, w);
                g_free(w);
            }
            g_free(pl);
        }
        if (r->kind == OBS_FRAME_GENOTYPES || r->kind == OBS_FRAME_GENOME)
        {   uint8_t *pl = rec_payload(m, r);
            uint32_t c = 0;
            TgGeno *g;

            if (r->kind == OBS_FRAME_GENOME)
                add_genome(m, pl, r->len);
            else if ((g = dec_genos(pl, r->len, &c)))
            {   add_pop(m, r->inst, g, c);
                g_free(g);
            }
            g_free(pl);
        }
    }
    tg_model_seek(m, m->instants->len - 1);
    m->ended = true;
    return true;
}

void tg_model_seek(TgModel *m, uint32_t i)
{   uint64_t t;
    int32_t latest[OBS_FRAME_AGORA + 1];
    uint32_t k, f;

    if (!m->file || !m->instants->len)
        return;
    if (i >= m->instants->len)
        i = m->instants->len - 1;
    m->pos = i;
    t = g_array_index(m->instants, uint64_t, i);
    for (k = 0; k <= OBS_FRAME_AGORA; k++)
        latest[k] = -1;
    /* the latest frame of each kind up to the instant; kinds 8 and 9
     * (births, experiment) are not shown, nor events (12) and
     * artifacts (13) */
    for (f = 0; f < m->frames->len; f++)
    {   RecFrame *r = g_ptr_array_index(m->frames, f);

        if (r->inst <= t && r->kind <= OBS_FRAME_AGORA &&
            r->kind != OBS_FRAME_GENOME && r->kind != OBS_FRAME_BIRTHS &&
            r->kind != OBS_FRAME_EXP && r->kind != OBS_FRAME_EVENTS &&
            r->kind != OBS_FRAME_ARTIFACT)
            latest[r->kind] = (int32_t)f;
    }
    free_view(&m->view);
    for (k = 0; k <= OBS_FRAME_AGORA; k++)
        if (latest[k] >= 0)
        {   RecFrame *r = g_ptr_array_index(m->frames, latest[k]);
            uint8_t *pl = rec_payload(m, r);

            apply(m, r->kind, r->inst, pl, r->len);
            g_free(pl);
        }
    m->view.inst = t;
    m->notify(m, TG_CHANGED_FRAME, m->data);
}

/* ---- a genebank directory, read with arg ---- */

/* one genotype file written by arg x: header lines, then CODE */
static bool read_genotype(TgModel *m, const char *path, GArray *genos)
{   char *text = nullptr, **lines, *code;
    TgGeno g = { 0 };
    GByteArray *ops;
    bool incode = false;
    int i;

    if (!g_file_get_contents(path, &text, nullptr, nullptr))
        return false;
    lines = g_strsplit(text, "\n", -1);
    ops = g_byte_array_new();
    for (i = 0; lines[i]; i++)
    {   const char *l = lines[i];
        unsigned sz, om, oi;
        char lb[4], pl[4], mn[32];
        unsigned hi, lo, op, idx;

        if (sscanf(l, "genotype: %4u%3s genetic: %*s parent genotype: "
            "%4u%3s", &sz, lb, &om, pl) == 4)
        {   g.size = sz;
            memcpy(g.label, lb, 4);
            g.psize = om;
            memcpy(g.plabel, pl, 4);
        }
        else if (sscanf(l, "Origin: InstExe: %u,%u", &om, &oi) == 2)
        {   g.origin_m = om;
            g.origin_i = oi;
        }
        else if (sscanf(l, "MaxPropPop: %*f MaxPropInst: %*f MaxPop: %u",
            &om) == 1)
            g.maxpop = om;
        else if (!strncmp(l, "CODE", 4))
            incode = true;
        else if (incode && sscanf(l, "%31s ; %x %x %u", mn, &hi, &lo, &idx)
            == 4)
        {   /* "nop1    ; 000 01   0": the opcode is the second hex field */
            op = lo & 0xff;
            (void)hi;
            while (m->mnem->len <= op)
                g_ptr_array_add(m->mnem, g_strdup("?"));
            if (!strcmp(g_ptr_array_index(m->mnem, op), "?"))
            {   g_free(g_ptr_array_index(m->mnem, op));
                g_ptr_array_index(m->mnem, op) = g_strdup(mn);
            }
            g_byte_array_append(ops, (const uint8_t *)&(uint8_t){ (uint8_t)op },
                1);
        }
    }
    g_strfreev(lines);
    g_free(text);
    if (!g.size)
    {   g_byte_array_unref(ops);
        return false;
    }
    g.pop = g.maxpop;            /* the genebank has no current count */
    g.mem = g.maxpop * g.size;
    g_array_append_val(genos, g);
    code = genome_key(g.size, g.label);
    {   TgGenome *x = g_new0(TgGenome, 1);

        x->key.size = g.size;
        memcpy(x->key.label, g.label, 4);
        x->n = ops->len;
        x->ops = g_memdup2(ops->data, ops->len ? ops->len : 1);
        g_hash_table_replace(m->genomes, code, x);
    }
    g_byte_array_unref(ops);
    return true;
}

/* the last report in tierra.log: "ie<M> gn<G> ..." and "nc.. ng.. ns.." */
static void read_log(TgModel *m, const char *dir)
{   char *path = g_build_filename(dir, "tierra.log", nullptr), *text = nullptr;
    char **lines;
    TgStats *s;
    int i;

    if (!g_file_get_contents(path, &text, nullptr, nullptr))
    {   g_free(path);
        return;
    }
    s = g_new0(TgStats, 1);
    lines = g_strsplit(text, "\n", -1);
    for (i = 0; lines[i]; i++)
    {   unsigned ie, nc, ng, ns, sp;
        double gn;

        if (sscanf(lines[i], "ie%u gn%lf", &ie, &gn) == 2)
        {   s->inst = (uint64_t)ie * 1000000u;
            s->generations = gn;
        }
        else if (sscanf(lines[i], "nc%u ng%u ns%u sp%u", &nc, &ng, &ns, &sp)
            == 4)
        {   s->ncells = nc;
            s->ngeno = ng;
            s->nsizes = ns;
            s->speed = sp;
        }
    }
    g_strfreev(lines);
    g_free(text);
    g_free(path);
    m->view.stats = s;
    m->view.inst = s->inst;
}

/* genotypes by origin time and size, weighted by their largest population:
 * what a genebank can say about the course of the run */
static void origin_history(TgModel *m)
{   uint64_t last = 0;
    uint32_t i, b, nb = 200, maxsize = 0;

    for (i = 0; i < m->view.ngenos; i++)
    {   const TgGeno *g = &m->view.genos[i];
        uint64_t t = (uint64_t)g->origin_m * 1000000u + g->origin_i;
        if (t > last)
            last = t;
        if (g->size + 1 > maxsize)
            maxsize = g->size + 1;
    }
    if (!m->view.ngenos)
        return;
    for (b = 0; b < nb; b++)
    {   TgPopSample s = { .inst = (last + 1) * (b + 1) / nb,
            .nsize = maxsize };

        s.pop = g_new0(uint32_t, maxsize);
        g_array_append_val(m->pop, s);
    }
    for (i = 0; i < m->view.ngenos; i++)
    {   const TgGeno *g = &m->view.genos[i];
        uint64_t t = (uint64_t)g->origin_m * 1000000u + g->origin_i;

        b = (uint32_t)(t * nb / (last + 1));
        g_array_index(m->pop, TgPopSample, b).pop[g->size] += g->maxpop;
    }
}

/* remove a directory tree of our own temporary copies */
static void rm_tree(const char *path)
{   GDir *d = g_dir_open(path, 0, nullptr);
    const char *e;

    while (d && (e = g_dir_read_name(d)))
    {   char *p = g_build_filename(path, e, nullptr);

        if (g_file_test(p, G_FILE_TEST_IS_DIR) &&
            !g_file_test(p, G_FILE_TEST_IS_SYMLINK))
            rm_tree(p);
        else
            g_remove(p);
        g_free(p);
    }
    if (d)
        g_dir_close(d);
    g_rmdir(path);
}

bool tg_model_open_genebank(TgModel *m, const char *dir, const char *arg,
    GError **err)
{   char *tmp = g_dir_make_tmp("tierra-gui-XXXXXX", err), *map;
    GArray *genos = g_array_new(false, false, sizeof(TgGeno));
    GDir *d;
    const char *e;
    uint32_t narch = 0;

    if (!tmp)
        return false;
    reset(m);
    if (!(d = g_dir_open(dir, 0, err)))
        goto fail;
    /* arg needs opcode.map in its directory, and writes there: work on
     * copies, never in the run's directory */
    map = g_build_filename(dir, "opcode.map", nullptr);
    {   GFile *src = g_file_new_for_path(map), *dst;
        char *to = g_build_filename(tmp, "opcode.map", nullptr);

        dst = g_file_new_for_path(to);
        g_file_copy(src, dst, G_FILE_COPY_OVERWRITE, nullptr, nullptr,
            nullptr, nullptr);
        g_object_unref(src);
        g_object_unref(dst);
        g_free(to);
    }
    g_free(map);
    while ((e = g_dir_read_name(d)))
    {   char *from, *to, *sub;
        GFile *src, *dst;
        GSubprocessLauncher *l;
        GSubprocess *p;
        GDir *x;
        const char *f;

        if (!g_str_has_suffix(e, ".gen"))
            continue;
        sub = g_build_filename(tmp, e, nullptr);
        g_mkdir(sub, 0700);
        from = g_build_filename(dir, e, nullptr);
        to = g_build_filename(sub, e, nullptr);
        src = g_file_new_for_path(from);
        dst = g_file_new_for_path(to);
        g_file_copy(src, dst, G_FILE_COPY_OVERWRITE, nullptr, nullptr,
            nullptr, nullptr);
        g_object_unref(src);
        g_object_unref(dst);
        {   char *mf = g_build_filename(tmp, "opcode.map", nullptr),
                *mt = g_build_filename(sub, "opcode.map", nullptr);
            GFile *a = g_file_new_for_path(mf), *b = g_file_new_for_path(mt);

            g_file_copy(a, b, G_FILE_COPY_OVERWRITE, nullptr, nullptr,
                nullptr, nullptr);
            g_object_unref(a);
            g_object_unref(b);
            g_free(mf);
            g_free(mt);
        }
        l = g_subprocess_launcher_new(G_SUBPROCESS_FLAGS_STDOUT_SILENCE |
            G_SUBPROCESS_FLAGS_STDERR_SILENCE);
        g_subprocess_launcher_set_cwd(l, sub);
        p = g_subprocess_launcher_spawn(l, nullptr, arg, "x", e, nullptr);
        if (p)
        {   g_subprocess_wait(p, nullptr, nullptr);
            g_object_unref(p);
        }
        g_object_unref(l);
        if ((x = g_dir_open(sub, 0, nullptr)))
        {   while ((f = g_dir_read_name(x)))
                if (strlen(f) == 7 && g_ascii_isdigit(f[0]))
                {   char *gp = g_build_filename(sub, f, nullptr);
                    read_genotype(m, gp, genos);
                    g_free(gp);
                }
            g_dir_close(x);
        }
        narch++;
        g_free(from);
        g_free(to);
        g_free(sub);
    }
    g_dir_close(d);
    if (!narch || !genos->len)
    {   g_set_error(err, G_IO_ERROR, G_IO_ERROR_NOT_FOUND,
            "%s holds no genebank archive (*.gen) that arg could read", dir);
        goto fail;
    }
    m->view.ngenos = genos->len;
    m->view.genos = (TgGeno *)g_array_free(genos, false);
    genos = nullptr;
    read_log(m, dir);
    origin_history(m);
    m->genebank = true;
    m->ended = true;
    m->source = g_strdup(dir);
    rm_tree(tmp);
    g_free(tmp);
    m->notify(m, TG_CHANGED_FRAME, m->data);
    return true;
fail:
    if (genos)
        g_array_unref(genos);
    rm_tree(tmp);
    g_free(tmp);
    reset(m);
    return false;
}

/* ---- live ---- */

static void sendreq(TgModel *m, uint16_t type, const uint8_t *x, uint32_t n)
{   uint8_t b[OBS_HDRSIZE + 32];

    if (!m->sock)
        return;
    obs_header(b, type, 4 + n);
    obs_put32(b + OBS_HDRSIZE, ++m->reqid);
    if (n)
        memcpy(b + OBS_HDRSIZE + 4, x, n);
    g_socket_send(m->sock, (const char *)b, OBS_HDRSIZE + 4 + n, nullptr,
        nullptr);
}

static void round_now(TgModel *m)
{   uint16_t t;

    m->pending = 0;
    for (t = OBS_REQ_SOUPMAP; t <= OBS_REQ_STATS; t++)
    {   /* the soup map is the costly one for the simulator: not every
         * round (B4) */
        if (t == OBS_REQ_SOUPMAP && m->map_every > 1 &&
            m->rounds % m->map_every)
            continue;
        sendreq(m, t, nullptr, 0);
        m->pending++;
    }
    /* world W: asked until a WORLD frame says it is off; the cell map
     * comes with the soup map */
    if (m->world != 0)
    {   sendreq(m, OBS_REQ_WORLD, nullptr, 0);
        m->pending++;
        if (m->world == 1 && (m->map_every <= 1 ||
            m->rounds % m->map_every == 0))
        {   sendreq(m, OBS_REQ_EMAP, nullptr, 0);
            m->pending++;
        }
    }
    m->rounds++;
    if (m->multi)
    {   sendreq(m, OBS_REQ_MIGRATION, nullptr, 0);
        m->pending++;
        if (m->agora != 0)  /* asked until a frame says there is none */
        {   sendreq(m, OBS_REQ_AGORA, nullptr, 0);
            m->pending++;
        }
    }
}

static gboolean round_timer(void *data)
{   TgModel *m = data;

    m->timer = 0;
    if (m->sock)
        round_now(m);
    return G_SOURCE_REMOVE;
}

static void round_done(TgModel *m)
{   if (m->pending && --m->pending == 0)
    {   if (!m->timer && !m->manual)
            m->timer = g_timeout_add(ROUND_MS, round_timer, m);
        m->notify(m, TG_CHANGED_ROUND, m->data);
    }
}

/* drop the transfers shown long enough, and the trials kept long
 * enough */
static void prune_transfers(TgModel *m, gint64 now)
{   guint k = 0;

    while (k < m->transfers->len && now - g_array_index(m->transfers,
        TgTransfer, k).at > TG_TRANSFER_US)
        k++;
    if (k)
        g_array_remove_range(m->transfers, 0, k);
    k = 0;
    while (k < m->trials->len && now - g_array_index(m->trials,
        TgTrial, k).at > TG_TRIALS_US)
        k++;
    if (k)
        g_array_remove_range(m->trials, 0, k);
}

/* an EVENTS frame (sent unasked): u32 dropped, u32 n, n records of 32
 * bytes (u32 kind, u64 work units, five u32); the transfers and the
 * trials are kept */
static void events_frame(TgModel *m, const uint8_t *p, uint32_t len)
{   gint64 now = g_get_monotonic_time();
    uint32_t n, k;

    prune_transfers(m, now);
    if (len < 8)
        return;
    n = obs_get32(p + 4);
    for (k = 0; k < n && 8 + 32 * (k + 1) <= len; k++)
    {   const uint8_t *e = p + 8 + 32 * k;
        uint32_t f2 = obs_get32(e + 20);
        TgTransfer t;

        if (obs_get32(e) == OBS_ECO_TRIAL)
        {   TgTrial r;
            uint32_t f3 = obs_get32(e + 24);

            r.cell = obs_get32(e + 28);
            r.entry = obs_get32(e + 16);
            r.steps = f2;
            r.mask = (uint16_t)(f3 & 0x1ffu);
            r.sham = (f3 >> 15) & 1u;
            r.at = now;
            g_array_append_val(m->trials, r);
            continue;
        }
        if (obs_get32(e) != OBS_ECO_TRANSFER)
            continue;
        t.src = obs_get32(e + 12);
        t.dst = obs_get32(e + 16);
        t.n = f2 & 0xffu;
        t.cls = (uint8_t)((f2 >> 8) & 0x7fu);
        t.sham = (f2 >> 15) & 1u;
        t.at = now;
        g_array_append_val(m->transfers, t);
    }
    if (m->transfers->len > 4096)
        g_array_remove_range(m->transfers, 0, m->transfers->len - 4096);
    if (m->trials->len > 65536)
        g_array_remove_range(m->trials, 0, m->trials->len - 65536);
    m->notify(m, TG_CHANGED_FRAME, m->data);
}

const TgTransfer *tg_model_transfers(const TgModel *m, uint32_t *n)
{   prune_transfers((TgModel *)m, g_get_monotonic_time());
    *n = m->transfers->len;
    return (const TgTransfer *)m->transfers->data;
}

const TgTrial *tg_model_trials(const TgModel *m, uint32_t *n)
{   prune_transfers((TgModel *)m, g_get_monotonic_time());
    *n = m->trials->len;
    return (const TgTrial *)m->trials->data;
}

static void live_frame_end(TgModel *m)
{   if (m->cur_kind == OBS_FRAME_EVENTS)    /* unasked: not in the round */
    {   events_frame(m, m->cur, m->cur_len);
        g_clear_pointer(&m->cur, g_free);
        return;
    }
    apply(m, m->cur_kind, m->cur_inst, m->cur, m->cur_len);
    if (m->cur_kind == OBS_FRAME_EMAP && !m->events)
    {   m->events = true;   /* ecology E: the transfers of take */
        sendreq(m, OBS_SUB_EVENTS, nullptr, 0);
    }
    if (m->cur_kind == OBS_FRAME_GENOTYPES)
        add_pop(m, m->cur_inst, m->view.genos, m->view.ngenos);
    if (m->cur_kind == OBS_FRAME_AGORA)
        m->agora = m->view.agora != nullptr;
    if (m->cur_kind == OBS_FRAME_WORLD)
    {   m->world = m->view.world != nullptr;
        if (m->view.world)
            add_task(m, m->cur_inst, m->view.world);
    }
    if (m->cur_kind == OBS_FRAME_STATS && m->view.stats)
    {   gint64 now = g_get_monotonic_time();
        TgHistPoint h = { m->view.stats->inst, m->view.stats->ncells,
            m->view.stats->avgsize, m->view.stats->ngeno };

        g_array_append_val(m->hist, h);

        if (m->rate_time && m->view.stats->inst > m->rate_inst &&
            now > m->rate_time)
            m->rate = (double)(m->view.stats->inst - m->rate_inst) /
                (double)(now - m->rate_time);
        if (!m->rate_time || now - m->rate_time > 1000000)
        {   m->rate_time = now;
            m->rate_inst = m->view.stats->inst;
        }
    }
    m->notify(m, m->cur_kind == OBS_FRAME_GENOME ||
        m->cur_kind == OBS_FRAME_ARTIFACT ? TG_CHANGED_GENOME :
        TG_CHANGED_FRAME, m->data);
    /* genomes, artifacts and soup stretches are asked outside the
     * rounds */
    if (m->cur_kind != OBS_FRAME_GENOME && m->cur_kind != OBS_FRAME_SOUP &&
        m->cur_kind != OBS_FRAME_ARTIFACT)
        round_done(m);
    g_clear_pointer(&m->cur, g_free);
}

static void live_packet(TgModel *m, const uint8_t *b, size_t n)
{   uint16_t t = obs_check(b, n);
    const uint8_t *p = b + OBS_HDRSIZE;
    size_t len = n - OBS_HDRSIZE;

    switch (t)
    {   case OBS_HELLO:
            hello(m, p, len);
            m->notify(m, TG_CHANGED_STATE, m->data);
            round_now(m);
            break;
        case OBS_FRAME_BEGIN:
        {   uint32_t dropped;

            if (len < 28)
                break;
            /* frames the simulator dropped answered requests of this
             * round too: count them, or the round would wait for ever
             * (this frame is one more answer) */
            dropped = obs_get32(p + 20);
            while (dropped-- && m->pending > 1)
                m->pending--;
            g_free(m->cur);
            m->cur_id = obs_get32(p);
            m->cur_kind = obs_get32(p + 8);
            m->cur_inst = obs_get64(p + 12);
            m->cur_len = obs_get32(p + 24);
            m->cur = g_malloc0(m->cur_len ? m->cur_len : 1);
            break;
        }
        case OBS_FRAME_CHUNK:
        {   uint32_t at;

            if (len < 8 || !m->cur || obs_get32(p) != m->cur_id)
                break;
            at = obs_get32(p + 4);
            if (at + (len - 8) <= m->cur_len)
                memcpy(m->cur + at, p + 8, len - 8);
            break;
        }
        case OBS_FRAME_END:
            if (m->cur && len >= 4 && obs_get32(p) == m->cur_id)
                live_frame_end(m);
            break;
        case OBS_ACK:
            if (len >= 16)
                m->paused = obs_get32(p + 4) == OBS_PAUSED;
            m->notify(m, TG_CHANGED_STATE, m->data);
            break;
        case OBS_ERROR:
            /* a genotype table without the genebank, or a genome not in
             * memory: the round still counts this request as answered */
            if (len >= 8 && obs_get32(p + 4) == OBS_ERR_NOGENOME &&
                m->artreq && obs_get32(p) == m->artreq)
            {   m->artmissing = true;
                m->artreq = 0;
                m->notify(m, TG_CHANGED_GENOME, m->data);
            }
            else if (len >= 8 && obs_get32(p + 4) == OBS_ERR_NOGENOME)
            {   char *k = g_hash_table_lookup(m->genreq,
                    GUINT_TO_POINTER(obs_get32(p)));

                if (k)
                {   g_hash_table_add(m->missing, g_strdup(k));
                    g_hash_table_remove(m->genreq, GUINT_TO_POINTER(
                        obs_get32(p)));
                    m->notify(m, TG_CHANGED_GENOME, m->data);
                }
            }
            else if (len >= 10 && obs_get32(p + 4) == OBS_ERR_NOVAR)
            {   uint16_t l = obs_get16(p + 8);

                g_free(m->last_error);
                m->last_error = g_strndup((const char *)p + 10,
                    MIN(l, len - 10));
                m->notify(m, TG_CHANGED_ERROR, m->data);
            }
            else if (m->pending)
                round_done(m);
            break;
        case OBS_VALUE:
        {   uint16_t l1, l2;

            if (len < 6 || (l1 = obs_get16(p + 4)) > len - 6 ||
                len < 8u + l1 || (l2 = obs_get16(p + 6 + l1)) > len - 8 - l1)
                break;
            g_hash_table_replace(m->vars, g_strndup((const char *)p + 6, l1),
                g_strstrip(g_strndup((const char *)p + 8 + l1, l2)));
            m->notify(m, TG_CHANGED_VARS, m->data);
            break;
        }
    }
}

static gboolean on_socket(GSocket *s, GIOCondition cond, void *data)
{   TgModel *m = data;
    static uint8_t b[OBS_MAXMSG];
    gssize n;

    (void)cond;
    while ((n = g_socket_receive(s, (char *)b, sizeof b, nullptr,
        nullptr)) > 0)
        live_packet(m, b, (size_t)n);
    if (n == 0 || !g_socket_is_connected(s) ||
        (cond & (G_IO_HUP | G_IO_ERR)))
    {   m->ended = true;
        m->src = nullptr;
        g_clear_object(&m->sock);
        if (m->timer)
        {   g_source_remove(m->timer);
            m->timer = 0;
        }
        m->notify(m, TG_CHANGED_STATE, m->data);
        return G_SOURCE_REMOVE;
    }
    return G_SOURCE_CONTINUE;
}

char *tg_model_find_socket(void)
{   const char *rt = g_get_user_runtime_dir();
    char *dir = g_build_filename(rt, "tierra", nullptr), *found = nullptr;
    GDir *d = g_dir_open(dir, 0, nullptr);
    const char *e;
    int n = 0;

    while (d && (e = g_dir_read_name(d)))
        if (g_str_has_suffix(e, ".sock"))
        {   g_free(found);
            found = g_build_filename(dir, e, nullptr);
            n++;
        }
    if (d)
        g_dir_close(d);
    g_free(dir);
    if (n != 1)
        g_clear_pointer(&found, g_free);
    return found;
}

bool tg_model_connect(TgModel *m, const char *path, GError **err)
{   GSocketAddress *a;
    GSocket *s;

    reset(m);
    if (!(s = g_socket_new(G_SOCKET_FAMILY_UNIX, G_SOCKET_TYPE_SEQPACKET,
        G_SOCKET_PROTOCOL_DEFAULT, err)))
        return false;
    a = g_unix_socket_address_new(path);
    if (!g_socket_connect(s, a, nullptr, err))
    {   g_object_unref(a);
        g_object_unref(s);
        return false;
    }
    g_object_unref(a);
    g_socket_set_blocking(s, false);
    m->sock = s;
    m->source = g_strdup(path);
    m->src = g_socket_create_source(s, G_IO_IN | G_IO_HUP | G_IO_ERR,
        nullptr);
    g_source_set_callback(m->src, (GSourceFunc)(void (*)(void))on_socket,
        m, nullptr);
    g_source_attach(m->src, nullptr);
    g_source_unref(m->src);
    return true;
}

void tg_model_disconnect(TgModel *m)
{   if (m->src)
    {   g_source_destroy(m->src);
        m->src = nullptr;
    }
    g_clear_object(&m->sock);
    if (m->timer)
    {   g_source_remove(m->timer);
        m->timer = 0;
    }
    g_clear_pointer(&m->cur, g_free);
    m->pending = 0;
}

/* a request with a string after the request id */
static void sendreq_str(TgModel *m, uint16_t type, const char *str)
{   size_t n = strlen(str);
    uint8_t *b;

    if (!m->sock || n > 120)
        return;
    b = g_malloc(OBS_HDRSIZE + 6 + n);
    obs_header(b, type, (uint32_t)(6 + n));
    obs_put32(b + OBS_HDRSIZE, ++m->reqid);
    obs_put16(b + OBS_HDRSIZE + 4, (uint16_t)n);
    memcpy(b + OBS_HDRSIZE + 6, str, n);
    g_socket_send(m->sock, (const char *)b, OBS_HDRSIZE + 6 + n, nullptr,
        nullptr);
    g_free(b);
}

void tg_model_save(TgModel *m)
{   sendreq(m, OBS_CMD_SAVE, nullptr, 0);
}

void tg_model_quit(TgModel *m)
{   sendreq(m, OBS_CMD_QUIT, nullptr, 0);
}

void tg_model_set_var(TgModel *m, const char *line)
{   sendreq_str(m, OBS_CMD_SET, line);
}

void tg_model_query_var(TgModel *m, const char *name)
{   sendreq_str(m, OBS_REQ_VAR, name);
}

const char *tg_model_var(const TgModel *m, const char *name)
{   return g_hash_table_lookup(m->vars, name);
}

const char *tg_model_last_error(const TgModel *m)
{   return m->last_error;
}

void tg_model_pause(TgModel *m)
{   sendreq(m, OBS_CMD_PAUSE, nullptr, 0);
}

void tg_model_resume(TgModel *m)
{   sendreq(m, OBS_CMD_RESUME, nullptr, 0);
}

void tg_model_step(TgModel *m, uint64_t n)
{   uint8_t x[8];

    obs_put64(x, n);
    sendreq(m, OBS_CMD_STEP, x, 8);
}

void tg_model_request_genome(TgModel *m, uint32_t size, const char *label)
{   uint8_t x[8] = { 0 };
    char *k = genome_key(size, label);

    obs_put32(x, size);
    memcpy(x + 4, label, strnlen(label, 3));
    g_hash_table_remove(m->missing, k);
    sendreq(m, OBS_REQ_GENOME, x, 8);
    g_hash_table_replace(m->genreq, GUINT_TO_POINTER(m->reqid), k);
}

void tg_model_request_artifact(TgModel *m, uint32_t slot)
{   uint8_t x[4];

    if (!m->sock)
        return;
    obs_put32(x, slot);
    sendreq(m, OBS_REQ_ARTIFACT, x, 4);
    m->artreq = m->reqid;
    m->artslot = slot;
    m->artmissing = false;
}

const TgArtCode *tg_model_artifact(const TgModel *m, uint32_t slot)
{   return m->art && m->art->rec.slot == slot ? m->art : nullptr;
}

bool tg_model_artifact_missing(const TgModel *m, uint32_t slot)
{   return m->artmissing && m->artslot == slot;
}

void tg_model_request_soup(TgModel *m, uint32_t addr, uint32_t n)
{   uint8_t x[8];

    if (!m->sock)
        return;
    obs_put32(x, addr);
    obs_put32(x + 4, n);
    sendreq(m, OBS_REQ_SOUP, x, 8);
}

bool tg_model_genome_missing(const TgModel *m, uint32_t size,
    const char *label)
{   char *k = genome_key(size, label);
    bool r = g_hash_table_contains(m->missing, k);

    g_free(k);
    return r;
}

void tg_model_set_map_every(TgModel *m, uint32_t n)
{   m->map_every = n ? n : 1;
}

void tg_model_set_manual(TgModel *m, bool manual)
{   m->manual = manual;
}

void tg_model_round(TgModel *m)
{   if (m->sock && !m->pending)
        round_now(m);
}

void tg_model_round_abandon(TgModel *m)
{   m->pending = 0;
}

bool tg_model_round_busy(const TgModel *m)
{   return m->pending > 0;
}

/* ---- queries ---- */

bool tg_model_is_live(const TgModel *m) { return m->sock != nullptr; }
bool tg_model_is_genebank(const TgModel *m) { return m->genebank; }
bool tg_model_is_paused(const TgModel *m) { return m->paused; }
bool tg_model_has_ended(const TgModel *m) { return m->ended; }
const char *tg_model_source(const TgModel *m) { return m->source; }
uint32_t tg_model_soup_size(const TgModel *m) { return m->soupsize; }

/* RAM (step A7): its size, and its first slot in *base; 0 without */
uint32_t tg_model_ram(const TgModel *m, uint32_t *base)
{   *base = m->rambase;
    return m->ramsize;
}
double tg_model_rate(const TgModel *m) { return m->rate; }
uint32_t tg_model_ninstants(const TgModel *m) { return m->instants->len; }
uint32_t tg_model_position(const TgModel *m) { return m->pos; }
const TgView *tg_model_view(const TgModel *m) { return &m->view; }
uint32_t tg_model_npop(const TgModel *m) { return m->pop->len; }

const char *tg_model_mnemonic(const TgModel *m, uint8_t op)
{   return op < m->mnem->len ? g_ptr_array_index(m->mnem, op) : "?";
}

uint64_t tg_model_instant(const TgModel *m, uint32_t i)
{   return i < m->instants->len ? g_array_index(m->instants, uint64_t, i)
        : 0;
}

const TgPopSample *tg_model_pop(const TgModel *m, uint32_t i)
{   return i < m->pop->len ? &g_array_index(m->pop, TgPopSample, i)
        : nullptr;
}

void tg_model_set_multi(TgModel *m, bool multi)
{   m->multi = multi;
}

uint32_t tg_model_nhist(const TgModel *m) { return m->hist->len; }

uint32_t tg_model_ntask(const TgModel *m) { return m->taskhist->len; }

const TgTaskPoint *tg_model_task(const TgModel *m, uint32_t i)
{   return i < m->taskhist->len ?
        &g_array_index(m->taskhist, TgTaskPoint, i) : nullptr;
}

const TgHistPoint *tg_model_hist(const TgModel *m, uint32_t i)
{   return i < m->hist->len ? &g_array_index(m->hist, TgHistPoint, i)
        : nullptr;
}

const TgGenome *tg_model_genome(const TgModel *m, uint32_t size,
    const char *label)
{   char *k = genome_key(size, label);
    const TgGenome *g = g_hash_table_lookup(m->genomes, k);

    g_free(k);
    return g;
}
