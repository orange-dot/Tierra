/* tierra-gui - watch a Tierra run, live or recorded (Phase 5)
 *
 *   tierra-gui [RECORDING | GENEBANK-DIRECTORY]
 *   tierra-gui --connect [SOCKET]
 *   tierra-gui --new CASE [--seed N] [--soups N]   (CASE "net": Ray's
 *                                                  network ancestor)
 *   tierra-gui --multi DIR/soups.list
 *   tierra-gui ... [--select SIZELABEL] [--color tasks|colony|size]
 *                  [--zoom Z[,FX,FY]] [--screenshot FILE [--size WxH]]
 *
 * RECORDING is a file from tierra-observe --record; a GENEBANK-DIRECTORY
 * is that of a finished run (its *.gen archives, read with arg, and
 * tierra.log). arg is $TIERRA_ARG, or next to this program, or in the
 * build tree (../tierra/arg), or on the PATH. --connect watches a
 * running simulator (tierra si --observe); without SOCKET, the only socket
 * in $XDG_RUNTIME_DIR/tierra/. --new starts a simulator on a reference case
 * (R0-a, R1-si1, R1-si2, R1-si3, R1-si8) in runs/live/, as the New run
 * button does, and watches it. --screenshot renders the window into a PNG
 * once the data is in, and quits (for tests; works under GDK_BACKEND=
 * broadway); --color and --zoom set the soup map's colouring and zoom
 * (Z times, centred on FX, FY, fractions of the map) first. In a world W
 * run the map can be coloured by credited tasks, a tile shows the phase
 * and the rewarded set, and a strip under the heatmap the tasks over
 * time. The GUI only observes: everything it shows comes from
 * observer frames (docs/observer.md).
 *
 * Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
 * all of it, under the terms of the Tierra license in tierra/license.h.
 */

#include <adwaita.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "model.h"
#include "views.h"

/* ---- a genotype row for the table ---- */

#define TG_TYPE_GENO_ITEM (tg_geno_item_get_type())
G_DECLARE_FINAL_TYPE(TgGenoItem, tg_geno_item, TG, GENO_ITEM, GObject)

struct _TgGenoItem
{   GObject parent;
    TgGeno g;
};

G_DEFINE_FINAL_TYPE(TgGenoItem, tg_geno_item, G_TYPE_OBJECT)

static void tg_geno_item_class_init(TgGenoItemClass *c) { (void)c; }
static void tg_geno_item_init(TgGenoItem *i) { (void)i; }

static TgGenoItem *geno_item_new(const TgGeno *g)
{   TgGenoItem *i = g_object_new(TG_TYPE_GENO_ITEM, nullptr);

    i->g = *g;
    return i;
}

/* ---- the application ---- */

typedef struct
{   AdwApplication *app;
    GtkWindow *win;
    AdwToastOverlay *toasts;
    AdwWindowTitle *title;
    TgModel *model;
    GtkWidget *soup, *pop, *stats, *legend, *soup_stack, *tasks;
    /* statistics tiles: caption, value, detail and an optional sparkline;
     * the sixth, world W, only in a world W run */
    GtkWidget *tile_val[9], *tile_sub[9], *spark[9], *tile[9], *tiles;
    /* the wide layout: the genome pane beside the table, not in a tab */
    GtkWidget *rstack, *rswitcher, *genome_page, *split;
    bool wide, want_wide;
    AdwStatusPage *nosoup;
    GtkColumnViewColumn *pop_col;
    GtkWidget *pause_btn, *step_btn, *mode_dd;
    GtkWidget *save_btn, *stop_btn, *params_btn, *rate_dd;

    /* a simulator this GUI started (New run) */
    GSubprocess *sim;
    char *sim_sock;
    guint conn_timer;
    int conn_tries;

    /* multi-soup runs: one connection per soup */
    TgModel *single_model;       /* the model outside multi-soup mode */
    GPtrArray *soups;            /* of SoupEntry*, nullptr if not multi */
    int focus;                   /* the soup the main views show */
    GtkWidget *left_stack, *left_switcher, *soups_grid, *lines, *matrix,
        *agora,
        *agora1;                 /* the Soup page's: one soup's uses */
    uint64_t prev_sent[TG_MAXSOUPS][TG_MAXSOUPS];
    double flow[TG_MAXSOUPS * TG_MAXSOUPS];
    char *multi_list;            /* soups.list being waited for */
    guint sync_timer;            /* the next round of every soup */
    guint sync_watch;            /* a round that does not finish */
    uint32_t map_every;          /* refresh: a soup map every n rounds */
    guint multi_timer;
    int multi_tries;

    /* the Parameters dialog */
    AdwDialog *params;
    GHashTable *param_rows;      /* name -> AdwEntryRow */
    AdwEntryRow *param_other;
    GListStore *genos;
    GtkSingleSelection *sel;
    GtkColumnView *table;
    GtkWidget *table_sw;
    double table_scroll;
    GtkTextView *gtext[2];
    GtkLabel *glabel[2];
    GtkWidget *replay_bar, *scale, *play_btn;
    guint play_timer;
    bool updating;
    gint64 table_last;           /* live: when the table was last rebuilt */
    unsigned pend;               /* live: changes not yet shown (on_live) */
    guint pend_timer;
    guint table_timer;           /* live: a rebuild waiting (table_request) */
    TgKey selected;
    uint32_t artsel;             /* ecology E: artifact record slot + 1 */
    TgColorMode mode;

    /* options */
    char *open_path, *connect_path, *shot_path, *select_arg, *new_case;
    char *color_arg;             /* --color */
    float zoom, zoom_x, zoom_y;  /* --zoom */
    bool show_params;            /* tests: open Parameters after 2.5 s */
    char *multi_arg;             /* --multi soups.list */
    int new_soups;               /* --new CASE --soups N */
    uint32_t new_seed;
    bool connect;
    int shot_w, shot_h;
    guint shot_timer;
    bool frozen;                 /* --screenshot: stop redrawing first */
    int shot_tries;
} App;

static void toast(App *a, const char *msg)
{   adw_toast_overlay_add_toast(a->toasts, adw_toast_new(msg));
}

static char *fmt_inst(uint64_t n)
{   if (n >= 1000000)
        return g_strdup_printf("%.1fM", (double)n / 1e6);
    if (n >= 1000)
        return g_strdup_printf("%.1fk", (double)n / 1e3);
    return g_strdup_printf("%" G_GUINT64_FORMAT, n);
}

/* ---- genome view ---- */

static bool is_nop(const char *mn)
{   return !strcmp(mn, "nop0") || !strcmp(mn, "nop1");
}

/* mark lines of g: nop templates, and the complement targets of every
 * template that follows a template-using instruction */
static void genome_tags(App *a, const TgGenome *g, uint8_t *tag)
{   uint32_t i, j, k;

    for (i = 0; i < g->n; i++)
        if (is_nop(tg_model_mnemonic(a->model, g->ops[i])))
            tag[i] |= 1;
    for (i = 0; i < g->n; i = j)
    {   uint32_t len;

        if (!(tag[i] & 1))
        {   j = i + 1;
            continue;
        }
        for (j = i; j < g->n && (tag[j] & 1); j++)
            ;
        len = j - i;
        if (i == 0)
            continue;               /* a template follows an instruction */
        /* search the genome for the complement of g->ops[i .. j) */
        for (k = 0; k + len <= g->n; k++)
        {   uint32_t t;
            bool ok = (k == 0 || !(tag[k - 1] & 1)) &&
                (k + len == g->n || !(tag[k + len] & 1));

            for (t = 0; t < len && ok; t++)
            {   const char *x = tg_model_mnemonic(a->model, g->ops[i + t]),
                    *y = tg_model_mnemonic(a->model, g->ops[k + t]);
                ok = is_nop(y) && strcmp(x, y);
            }
            if (ok)
                for (t = 0; t < len; t++)
                    tag[k + t] |= 2;
        }
    }
}

/* lines of a that have no partner in b, by a longest common subsequence
 * of the opcodes: the code one genome lacks against the other */
static void lcs_unmatched(const TgGenome *a, const TgGenome *b, uint8_t *tag)
{   uint32_t n = a->n, m = b->n, i, j;
    uint16_t *L;

    if (n > 4000 || m > 4000)
        return;
    L = g_new0(uint16_t, (size_t)(n + 1) * (m + 1));
#define AT(i, j) L[(size_t)(i) * (m + 1) + (j)]
    for (i = n; i-- > 0; )
        for (j = m; j-- > 0; )
            AT(i, j) = a->ops[i] == b->ops[j] ? AT(i + 1, j + 1) + 1 :
                MAX(AT(i + 1, j), AT(i, j + 1));
    for (i = 0, j = 0; i < n; )
        if (j < m && a->ops[i] == b->ops[j])
        {   i++;
            j++;
        }
        else if (j < m && AT(i, j + 1) >= AT(i + 1, j))
            j++;
        else
            tag[i++] |= 4;
#undef AT
    g_free(L);
}

static void genome_fill(App *a, int side, const TgGenome *g,
    const TgGenome *other, const char *head)
{   GtkTextBuffer *b = gtk_text_view_get_buffer(a->gtext[side]);
    GtkTextIter it;
    uint8_t *tag;
    uint32_t i;

    gtk_text_buffer_set_text(b, "", 0);
    gtk_label_set_text(a->glabel[side], head);
    if (!g)
        return;
    tag = g_new0(uint8_t, g->n ? g->n : 1);
    genome_tags(a, g, tag);
    if (other)
        lcs_unmatched(g, other, tag);
    gtk_text_buffer_get_end_iter(b, &it);
    for (i = 0; i < g->n; i++)
    {   char line[64];

        g_snprintf(line, sizeof line, "%4u  %s\n", i,
            tg_model_mnemonic(a->model, g->ops[i]));
        gtk_text_buffer_insert_with_tags_by_name(b, &it, line, -1,
            (tag[i] & 4) ? "unmatched" : "plain",
            (tag[i] & 2) ? "target" : (tag[i] & 1) ? "template" : "plain",
            nullptr);
    }
    g_free(tag);
}

static const TgGeno *find_geno(App *a, const TgKey *k)
{   const TgView *v = tg_model_view(a->model);
    uint32_t i;

    for (i = 0; i < v->ngenos; i++)
        if (v->genos[i].size == k->size && !memcmp(v->genos[i].label,
            k->label, 3))
            return &v->genos[i];
    return nullptr;
}

/* ecology E: the artifact picked in the soup map, beside its layer's
 * genome (the parts that differ marked, as for a genotype and its
 * parent) */
static void artifact_update(App *a)
{   uint32_t slot = a->artsel - 1;
    const TgArtCode *art = tg_model_artifact(a->model, slot);
    const TgGenome *lay = nullptr;
    TgGenome code;
    char head[2][224];

    if (!art)
    {   genome_fill(a, 0, nullptr, nullptr,
            tg_model_artifact_missing(a->model, slot) ?
            "artifact (no longer in the soup)" :
            "artifact (waiting for the simulator)");
        genome_fill(a, 1, nullptr, nullptr, "");
        return;
    }
    code.key.size = art->n;
    memcpy(code.key.label, "art", 4);
    code.n = art->n;
    code.ops = art->ops;
    if (art->rec.aid)   /* an agora entry: no layer in this soup */
    {   g_snprintf(head[0], sizeof head[0], "agora entry %u from soup %u at "
            "%u, %u instructions, used %u time%s here", art->rec.aid,
            art->rec.origin, art->rec.addr, art->n, art->rec.uses,
            art->rec.uses == 1 ? "" : "s");
        genome_fill(a, 0, &code, nullptr, head[0]);
        genome_fill(a, 1, nullptr, nullptr, "");
        return;
    }
    lay = tg_model_genome(a->model, art->rec.lsize, art->rec.label);
    g_snprintf(head[0], sizeof head[0], "artifact %u at %u, %u "
        "instructions, used %u time%s", art->rec.serial, art->rec.addr,
        art->n, art->rec.uses, art->rec.uses == 1 ? "" : "s");
    g_snprintf(head[1], sizeof head[1], "laid by %04u%s (%s; %u task%s "
        "credited to it, %u shield%s)%s", art->rec.lsize, art->rec.label,
        art->layer ? "alive" : "dead", art->royalties,
        art->royalties == 1 ? "" : "s", art->shields,
        art->shields == 1 ? "" : "s",
        lay ? "" : tg_model_genome_missing(a->model,
        art->rec.lsize, art->rec.label) ?
        " (no longer in the simulator's memory)" :
        " (waiting for the simulator)");
    genome_fill(a, 0, &code, lay, head[0]);
    genome_fill(a, 1, lay, &code, head[1]);
}

static void genome_update(App *a)
{   const TgGeno *g = a->selected.size ? find_geno(a, &a->selected) :
        nullptr;
    const TgGenome *mine = nullptr, *par = nullptr;
    char head[2][128];

    if (a->artsel)
    {   artifact_update(a);
        return;
    }
    if (!a->selected.size)
    {   genome_fill(a, 0, nullptr, nullptr, "Select a genotype in the soup "
            "map or the table");
        genome_fill(a, 1, nullptr, nullptr, "");
        return;
    }
    mine = tg_model_genome(a->model, a->selected.size, a->selected.label);
    if (g && g->psize)
        par = tg_model_genome(a->model, g->psize, g->plabel);
    {   bool live = tg_model_is_live(a->model);
        const char *absent = live ? " (waiting for the simulator)" :
            tg_model_is_genebank(a->model) ? " (not in the genebank)" :
            " (not in the recording)",
            *gone = " (no longer in the simulator's memory)";

        g_snprintf(head[0], sizeof head[0], "%04u%s%s", a->selected.size,
            a->selected.label, mine ? "" : live && tg_model_genome_missing(
            a->model, a->selected.size, a->selected.label) ? gone : absent);
        if (g && g->psize)
            g_snprintf(head[1], sizeof head[1], "parent %04u%s%s", g->psize,
                g->plabel, par ? "" : live && tg_model_genome_missing(
                a->model, g->psize, g->plabel) ? gone : absent);
        else
            g_snprintf(head[1], sizeof head[1], "parent unknown");
    }
    genome_fill(a, 0, mine, par, head[0]);
    genome_fill(a, 1, par, mine, head[1]);
}

static void select_genotype(App *a, const TgKey *k)
{   const TgGeno *g;

    a->selected = *k;
    a->artsel = 0;
    if (tg_model_is_live(a->model))
    {   tg_model_request_genome(a->model, k->size, k->label);
        if ((g = find_geno(a, k)) && g->psize)
            tg_model_request_genome(a->model, g->psize, g->plabel);
    }
    genome_update(a);
}

/* ---- the genotype table ---- */

/* the table is refilled at every frame: put the scroll position back
 * once the new rows are laid out (B1) */
static void table_scroll_back(void *data)
{   App *a = data;
    GtkAdjustment *adj = gtk_scrolled_window_get_vadjustment(
        GTK_SCROLLED_WINDOW(a->table_sw));

    gtk_adjustment_set_value(adj, a->table_scroll);
}

static void table_update(App *a)
{   const TgView *v = tg_model_view(a->model);
    GPtrArray *items = g_ptr_array_new_with_free_func(g_object_unref);
    GListModel *sorted;
    uint32_t i, n;

    for (i = 0; i < v->ngenos; i++)
        g_ptr_array_add(items, geno_item_new(&v->genos[i]));
    if (a->table_sw)
    {   a->table_scroll = gtk_adjustment_get_value(
            gtk_scrolled_window_get_vadjustment(
            GTK_SCROLLED_WINDOW(a->table_sw)));
        g_idle_add_once(table_scroll_back, a);
    }
    a->updating = true;
    g_list_store_splice(a->genos, 0,
        g_list_model_get_n_items(G_LIST_MODEL(a->genos)), items->pdata,
        items->len);
    g_ptr_array_unref(items);
    /* keep the selection on the same genotype */
    sorted = gtk_single_selection_get_model(a->sel);
    n = g_list_model_get_n_items(sorted);
    gtk_single_selection_set_selected(a->sel, GTK_INVALID_LIST_POSITION);
    for (i = 0; i < n && a->selected.size; i++)
    {   TgGenoItem *it = g_list_model_get_item(sorted, i);
        bool same = it->g.size == a->selected.size &&
            !memcmp(it->g.label, a->selected.label, 3);

        g_object_unref(it);
        if (same)
        {   gtk_single_selection_set_selected(a->sel, i);
            break;
        }
    }
    a->updating = false;
}

/* live, the genotype table is rebuilt at most once a TABLE_US: a rebuild
 * of a few thousand rows costs more than a frame, and frames come ten
 * times a second from each soup */
#define TABLE_US 1000000

static void table_due(void *data)
{   App *a = data;

    a->table_timer = 0;
    a->table_last = g_get_monotonic_time();
    table_update(a);
}

static void table_request(App *a)
{   gint64 now = g_get_monotonic_time();

    if (!tg_model_is_live(a->model) || now - a->table_last >= TABLE_US)
    {   if (a->table_timer)
            g_source_remove(a->table_timer);
        a->table_timer = 0;
        a->table_last = now;
        table_update(a);
    }
    else if (!a->table_timer)
        a->table_timer = g_timeout_add_once(
            (guint)((TABLE_US - (now - a->table_last)) / 1000 + 1),
            table_due, a);
}

static void on_table_select(GtkSingleSelection *s, GParamSpec *ps, void *data)
{   App *a = data;
    TgGenoItem *it;
    TgKey k;

    (void)ps;
    if (a->updating || !(it = gtk_single_selection_get_selected_item(s)))
        return;
    k.size = it->g.size;
    memcpy(k.label, it->g.label, 4);
    select_genotype(a, &k);
    tg_soup_view_set(TG_SOUP_VIEW(a->soup), tg_model_view(a->model),
        a->mode, &a->selected);
}

typedef enum { COL_GENO, COL_SIZE, COL_POP, COL_MEM, COL_ORIGIN,
    COL_PARENT } Col;

static void cell_setup(GtkSignalListItemFactory *f, GtkListItem *li,
    void *data)
{   GtkWidget *l = gtk_label_new(nullptr);

    (void)f;
    gtk_label_set_xalign(GTK_LABEL(l), GPOINTER_TO_INT(data) == COL_GENO ||
        GPOINTER_TO_INT(data) == COL_PARENT ? 0.0f : 1.0f);
    gtk_widget_add_css_class(l, "numeric");
    gtk_list_item_set_child(li, l);
}

static void cell_bind(GtkSignalListItemFactory *f, GtkListItem *li,
    void *data)
{   TgGenoItem *it = gtk_list_item_get_item(li);
    GtkLabel *l = GTK_LABEL(gtk_list_item_get_child(li));
    char t[64];

    (void)f;
    switch ((Col)GPOINTER_TO_INT(data))
    {   case COL_GENO:
            g_snprintf(t, sizeof t, "%04u%s", it->g.size, it->g.label);
            break;
        case COL_SIZE:
            g_snprintf(t, sizeof t, "%u", it->g.size);
            break;
        case COL_POP:
            g_snprintf(t, sizeof t, "%u", it->g.pop);
            break;
        case COL_MEM:
            g_snprintf(t, sizeof t, "%u", it->g.mem);
            break;
        case COL_ORIGIN:
            g_snprintf(t, sizeof t, "%u.%06u", it->g.origin_m,
                it->g.origin_i);
            break;
        case COL_PARENT:
            g_snprintf(t, sizeof t, "%04u%s", it->g.psize, it->g.plabel);
            break;
    }
    gtk_label_set_text(l, t);
}

static int cmp_u(uint64_t x, uint64_t y)
{   return x < y ? GTK_ORDERING_SMALLER : x > y ? GTK_ORDERING_LARGER :
        GTK_ORDERING_EQUAL;
}

static int sort_col(const void *pa, const void *pb, void *data)
{   const TgGeno *x = &((const TgGenoItem *)pa)->g,
        *y = &((const TgGenoItem *)pb)->g;

    switch ((Col)GPOINTER_TO_INT(data))
    {   case COL_GENO:
        case COL_SIZE:
            return x->size != y->size ? cmp_u(x->size, y->size) :
                strcmp(x->label, y->label);
        case COL_POP:
            return cmp_u(x->pop, y->pop);
        case COL_MEM:
            return cmp_u(x->mem, y->mem);
        case COL_ORIGIN:
            return cmp_u((uint64_t)x->origin_m * 1000000 + x->origin_i,
                (uint64_t)y->origin_m * 1000000 + y->origin_i);
        case COL_PARENT:
            return x->psize != y->psize ? cmp_u(x->psize, y->psize) :
                strcmp(x->plabel, y->plabel);
    }
    return 0;
}

static GtkWidget *build_table(App *a)
{   static const char *titles[] = { "Genotype", "Size", "Population",
        "Memory", "Origin", "Parent" };
    GtkSortListModel *sorted;
    GtkWidget *sw;
    GtkColumnViewColumn *pop_col = nullptr;
    int c;

    a->genos = g_list_store_new(TG_TYPE_GENO_ITEM);
    a->table = GTK_COLUMN_VIEW(gtk_column_view_new(nullptr));
    for (c = COL_GENO; c <= COL_PARENT; c++)
    {   GtkListItemFactory *f = gtk_signal_list_item_factory_new();
        GtkColumnViewColumn *col;

        g_signal_connect(f, "setup", G_CALLBACK(cell_setup),
            GINT_TO_POINTER(c));
        g_signal_connect(f, "bind", G_CALLBACK(cell_bind),
            GINT_TO_POINTER(c));
        col = gtk_column_view_column_new(titles[c], f);
        {   GtkCustomSorter *so = gtk_custom_sorter_new(sort_col,
                GINT_TO_POINTER(c), nullptr);
            gtk_column_view_column_set_sorter(col, GTK_SORTER(so));
            g_object_unref(so);
        }
        gtk_column_view_column_set_expand(col, c == COL_GENO);
        gtk_column_view_append_column(a->table, col);
        if (c == COL_POP)
            pop_col = col;
        else
            g_object_unref(col);
    }
    sorted = gtk_sort_list_model_new(G_LIST_MODEL(g_object_ref(a->genos)),
        g_object_ref(gtk_column_view_get_sorter(a->table)));
    a->sel = gtk_single_selection_new(G_LIST_MODEL(sorted));
    gtk_single_selection_set_autoselect(a->sel, false);
    gtk_single_selection_set_can_unselect(a->sel, true);
    gtk_column_view_set_model(a->table, GTK_SELECTION_MODEL(a->sel));
    g_signal_connect(a->sel, "notify::selected", G_CALLBACK(on_table_select),
        a);
    /* the most common first */
    gtk_column_view_sort_by_column(a->table, pop_col, GTK_SORT_DESCENDING);
    a->pop_col = pop_col;            /* keeps the reference */
    sw = gtk_scrolled_window_new();
    a->table_sw = sw;
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(sw),
        GTK_WIDGET(a->table));
    gtk_widget_set_vexpand(sw, true);
    return sw;
}

static void params_refresh(App *a);
static void leave_multi(App *a);

/* ---- updates from the model ---- */

static void tile_set(App *a, int i, const char *val, const char *sub)
{   gtk_label_set_text(GTK_LABEL(a->tile_val[i]), val);
    gtk_label_set_text(GTK_LABEL(a->tile_sub[i]), sub ? sub : "");
}

/* the sparklines: the statistics history up to the instant shown,
 * at most 300 points */
static void sparks_update(App *a, const TgView *v)
{   uint32_t n = tg_model_nhist(a->model), cnt = 0, i, k = 0, stride;
    uint64_t now = tg_model_is_live(a->model) ? UINT64_MAX : v->inst;
    float *y[3];
    int j;

    while (cnt < n && tg_model_hist(a->model, cnt)->inst <= now)
        cnt++;
    stride = cnt > 300 ? (cnt + 299) / 300 : 1;
    for (j = 0; j < 3; j++)
        y[j] = g_new(float, cnt / stride + 1);
    for (i = 0; i < cnt; i += stride, k++)
    {   const TgHistPoint *h = tg_model_hist(a->model, i);

        y[0][k] = (float)h->ncells;
        y[1][k] = (float)h->ngeno;
        y[2][k] = (float)h->avgsize;
    }
    tg_spark_set(TG_SPARK(a->spark[1]), y[0], k);
    tg_spark_set(TG_SPARK(a->spark[2]), y[1], k);
    tg_spark_set(TG_SPARK(a->spark[3]), y[2], k);
    for (j = 0; j < 3; j++)
        g_free(y[j]);
}

/* show or hide tile i (its flow box child); five or six tiles stay in
 * one row, seven or eight (ecology E) go in two of four, nine (E live,
 * with Trials) in two of five */
static void tile_show(App *a, int i, bool on)
{   bool e, t;

    gtk_widget_set_visible(gtk_widget_get_parent(a->tile[i]), on);
    e = gtk_widget_get_visible(gtk_widget_get_parent(a->tile[6])) ||
        gtk_widget_get_visible(gtk_widget_get_parent(a->tile[7]));
    t = gtk_widget_get_visible(gtk_widget_get_parent(a->tile[8]));
    gtk_flow_box_set_min_children_per_line(GTK_FLOW_BOX(a->tiles),
        t ? 5 : e ? 4 : 5);
    gtk_flow_box_set_max_children_per_line(GTK_FLOW_BOX(a->tiles),
        t ? 5 : e ? 4 : 8);
}

/* ecology E, live: the trials of the last ten seconds and the share
 * whose code offered a task */
static void trials_tile(App *a)
{   uint32_t n, k, hits = 0;
    const TgTrial *t = tg_model_trials(a->model, &n);
    char b[32], c[96];

    for (k = 0; k < n; k++)
        hits += t[k].mask != 0;
    if (!n)
    {   tile_set(a, 8, "–", "none in the last 10 s");
        return;
    }
    g_snprintf(b, sizeof b, "%.0f %%", 100.0 * hits / n);
    g_snprintf(c, sizeof c, "of %u in the last 10 s", n);
    tile_set(a, 8, b, c);
}

/* world W: the phase and the rewarded set */
static void world_tile(App *a, const TgView *v)
{   const TgWorld *w = v->world;
    GString *s;
    char b[64];
    int t;

    tile_show(a, 5, w != nullptr);
    tile_show(a, 6, w && (w->eco & 1));
    tile_show(a, 7, w && (w->eco & 2));
    tile_show(a, 8, w && (w->eco & 1) && tg_model_is_live(a->model));
    if (!w)
        return;
    if ((w->eco & 1) && tg_model_is_live(a->model))
        trials_tile(a);
    if (w->eco & 2)    /* ecology E: colonies of two or more */
    {   char c[96];

        g_snprintf(b, sizeof b, "%u", w->colonies);
        g_snprintf(c, sizeof c, "mean size %.1f",
            w->colonies ? (double)w->members / w->colonies : 0.0);
        tile_set(a, 7, b, c);
        g_snprintf(c, sizeof c, "%u colonies of two or more cells, %u "
            "cells in them", w->colonies, w->members);
        gtk_widget_set_tooltip_text(a->tile[7], c);
    }
    if (w->eco & 1)    /* ecology E: CPUs per cell */
    {   uint32_t n = w->cpus[0] + w->cpus[1] + w->cpus[2] + w->cpus[3];
        double mean = n ? (w->cpus[0] + 2.0 * w->cpus[1] + 3.0 *
            w->cpus[2] + 4.0 * w->cpus[3]) / n : 0;
        char c[96];

        g_snprintf(b, sizeof b, "%.2f", mean);
        g_snprintf(c, sizeof c, "2: %u · 3: %u · 4+: %u", w->cpus[1],
            w->cpus[2], w->cpus[3]);
        tile_set(a, 6, b, c);
    }
    g_snprintf(b, sizeof b, "set %s", (w->rewarded & 4u) ? "A" : "B");
    s = g_string_new(nullptr);
    if (w->period)
        g_string_printf(s, "phase %" G_GUINT64_FORMAT ":", w->phase);
    else
        g_string_assign(s, "static:");
    for (t = 0; t < TG_NTASK; t++)
        if (w->rewarded & (1u << t))
            g_string_append_printf(s, " %s", tg_task_names[t]);
    tile_set(a, 5, b, s->str);
    if (w->eco & 8u)   /* task pools (ED38): full bonuses left */
    {   g_string_append(s, "\ntask pools, full bonuses left:");
        for (t = 0; t < TG_NTASK; t++)
            g_string_append_printf(s, " %s %.1f", tg_task_names[t],
                w->pools[t] / 1000.0);
    }
    gtk_widget_set_tooltip_text(a->tile[5], s->str);
    g_string_free(s, true);
}

static void tiles_update(App *a, const TgView *v, const char *inst)
{   const TgStats *s = v->stats;
    char b[64], c[96];
    bool gb = tg_model_is_genebank(a->model);
    double rate = tg_model_is_live(a->model) ? tg_model_rate(a->model) : 0;

    if (!s)
    {   tile_set(a, 0, inst, rate > 0 ? "" : nullptr);
        for (int i = 1; i < 5; i++)
            tile_set(a, i, "–", "");
        world_tile(a, v);
        sparks_update(a, v);
        return;
    }
    if (rate > 0)
        g_snprintf(c, sizeof c, "generation %.0f · %.1f MIPS",
            s->generations, rate);
    else
        g_snprintf(c, sizeof c, "generation %.0f", s->generations);
    tile_set(a, 0, inst, c);
    g_snprintf(b, sizeof b, "%u", s->ncells);
    if (gb)
        g_snprintf(c, sizeof c, "%s", "");
    else
        g_snprintf(c, sizeof c, "births %u · deaths %u", s->births,
            s->deaths);
    tile_set(a, 1, b, c);
    g_snprintf(b, sizeof b, "%u", s->ngeno);
    g_snprintf(c, sizeof c, "%u sizes", s->nsizes);
    tile_set(a, 2, b, c);
    g_snprintf(b, sizeof b, "%u", s->avgsize);
    tile_set(a, 3, b, "instructions");
    if (s->maxgenpop_size)
    {   g_snprintf(b, sizeof b, "%04u%s", s->maxgenpop_size,
            s->maxgenpop_label);
        g_snprintf(c, sizeof c, "%u cells", s->maxpop);
        tile_set(a, 4, b, c);
    }
    else
        tile_set(a, 4, "–", nullptr);
    world_tile(a, v);
    sparks_update(a, v);
}

static void stats_update(App *a)
{   const TgView *v = tg_model_view(a->model);
    const TgStats *s = v->stats;
    char *inst = fmt_inst(v->inst), *t;
    const char *state = tg_model_is_live(a->model) ?
        (tg_model_is_paused(a->model) ? "paused" : "running") :
        tg_model_has_ended(a->model) && tg_model_ninstants(a->model) ?
        "recording" : tg_model_source(a->model) ? "ended" : "no run";

    t = g_strdup(s && tg_model_is_genebank(a->model) ? "The last report "
        "in tierra.log; births and deaths are not in a genebank." : "");
    gtk_label_set_text(GTK_LABEL(a->stats), t);
    gtk_widget_set_visible(a->stats, *t != 0);
    tiles_update(a, v, inst);
    adw_window_title_set_subtitle(a->title, tg_model_source(a->model) ?
        state : "open a recording or connect to a simulator");
    gtk_widget_set_sensitive(a->pause_btn, tg_model_is_live(a->model));
    gtk_widget_set_sensitive(a->step_btn, tg_model_is_live(a->model));
    gtk_widget_set_sensitive(a->save_btn, tg_model_is_live(a->model));
    gtk_widget_set_sensitive(a->params_btn, tg_model_is_live(a->model));
    gtk_widget_set_visible(a->rate_dd, tg_model_is_live(a->model));
    gtk_widget_set_sensitive(a->stop_btn, tg_model_is_live(a->model) ||
        a->sim != nullptr);
    gtk_button_set_icon_name(GTK_BUTTON(a->pause_btn),
        tg_model_is_paused(a->model) ? "media-playback-start-symbolic" :
        "media-playback-pause-symbolic");
    gtk_widget_set_visible(a->replay_bar, !tg_model_is_live(a->model) &&
        tg_model_ninstants(a->model) > 1);
    g_free(inst);
    g_free(t);
}

/* live, zoomed in: the opcodes of the slots in view */
static void soup_moved(void *data)
{   App *a = data;
    uint32_t addr, n;

    if (tg_model_is_live(a->model) &&
        tg_soup_view_window(TG_SOUP_VIEW(a->soup), &addr, &n))
        tg_model_request_soup(a->model, addr, n);
}

static void on_model(TgModel *m, unsigned what, void *data)
{   App *a = data;
    const TgView *v = tg_model_view(m);

    if (a->frozen)
        return;
    if (what & TG_CHANGED_ROUND)
        soup_moved(a);
    tg_soup_view_set_model(TG_SOUP_VIEW(a->soup), m);
    if (what & TG_CHANGED_FRAME)
    {   bool gb = tg_model_is_genebank(m);

        gtk_label_set_text(GTK_LABEL(a->legend), gb ?
            "Genotypes in the genebank by origin time and genome size, "
            "weighted by their largest population." : tg_model_ntask(m) ?
            "Population by genome size over time, log scale. Below it the "
            "share of cells credited with each task; tasks not rewarded at "
            "the time are dimmed." :
            "Population by genome size over time, log scale. Hosts and "
            "parasites show as separate bands.");
        gtk_column_view_column_set_title(a->pop_col, gb ?
            "Largest population" : "Population");
        if (v->map)
            gtk_stack_set_visible_child(GTK_STACK(a->soup_stack), a->soup);
        else
        {   adw_status_page_set_description(a->nosoup, gb ?
                "A genebank holds genotypes, not the soup. The table and "
                "the genome view show what it archived." :
                "Open a recording or connect to a simulator.");
            gtk_stack_set_visible_child(GTK_STACK(a->soup_stack),
                GTK_WIDGET(a->nosoup));
        }
        tg_soup_view_set(TG_SOUP_VIEW(a->soup), v, a->mode,
            a->selected.size ? &a->selected : nullptr);
        tg_pop_view_set(TG_POP_VIEW(a->pop), m,
            tg_model_is_live(m) ? 0 : v->inst);
        tg_task_view_set(TG_TASK_VIEW(a->tasks), m,
            tg_model_is_live(m) ? 0 : v->inst);
        gtk_widget_set_visible(a->tasks, tg_model_ntask(m) > 0);
        tg_agora_view_set(TG_AGORA_VIEW(a->agora1), &m, 1);
        table_request(a);
        if (!tg_model_is_live(m) && a->scale)
        {   a->updating = true;
            gtk_range_set_value(GTK_RANGE(a->scale),
                tg_model_position(m));
            a->updating = false;
        }
    }
    if (what & (TG_CHANGED_GENOME | TG_CHANGED_FRAME))
        genome_update(a);
    if (what & TG_CHANGED_VARS)
        params_refresh(a);
    if ((what & TG_CHANGED_ERROR) && tg_model_last_error(m))
        toast(a, tg_model_last_error(m));
    stats_update(a);
}

static void on_pick_artifact(uint32_t slot, void *data)
{   App *a = data;
    const TgView *v = tg_model_view(a->model);
    uint32_t i;

    if (!tg_model_is_live(a->model))
        return;     /* recordings hold no artifact code */
    a->artsel = slot + 1;
    tg_model_request_artifact(a->model, slot);
    for (i = 0; v->emap && i < v->emap->nart; i++)
        if (v->emap->arts[i].slot == slot && !v->emap->arts[i].aid)
            tg_model_request_genome(a->model, v->emap->arts[i].lsize,
                v->emap->arts[i].label);
    genome_update(a);
}

static void on_pick(const TgKey *k, void *data)
{   App *a = data;

    select_genotype(a, k);
    table_update(a);
    tg_soup_view_set(TG_SOUP_VIEW(a->soup), tg_model_view(a->model),
        a->mode, &a->selected);
}

/* live, a frame of each kind (soup map, cells, genotypes, world, ...)
 * arrives on its own, ten rounds a second from each soup, and each would
 * rebuild the soup map; changes are gathered and shown every LIVE_MS */
#define LIVE_MS 200

static void live_flush(void *data)
{   App *a = data;
    unsigned what = a->pend;

    a->pend = 0;
    a->pend_timer = 0;
    on_model(a->model, what, a);
}

/* the callback of the single model */
static void on_live(TgModel *m, unsigned what, void *data)
{   App *a = data;

    if (!tg_model_is_live(m) || a->frozen)
    {   on_model(m, what, a);
        return;
    }
    a->pend |= what;
    if (!a->pend_timer)
        a->pend_timer = g_timeout_add_once(LIVE_MS, live_flush, a);
}

/* ---- multi-soup runs ---- */

typedef struct
{   App *a;
    int index;
    TgModel *m;
    GtkWidget *box, *label, *map;
    char *sock;
    unsigned pend;               /* live: changes not yet shown */
    guint pend_timer;
} SoupEntry;

static void soup_entry_free(void *p)
{   SoupEntry *e = p;

    if (e->pend_timer)
        g_source_remove(e->pend_timer);
    tg_model_free(e->m);
    g_free(e->sock);
    g_free(e);
}

static void multi_overview(App *a)
{   TgModel *ms[TG_MAXSOUPS] = { 0 };
    uint32_t n = 0, i, j;

    if (!a->soups)
        return;
    for (i = 0; i < a->soups->len && n < TG_MAXSOUPS; i++)
        ms[n++] = ((SoupEntry *)g_ptr_array_index(a->soups, i))->m;
    tg_lines_view_set(TG_LINES_VIEW(a->lines), ms, n, a->focus);
    tg_agora_view_set(TG_AGORA_VIEW(a->agora), ms, n);
    /* the matrix: migrants mailed since the last migration frame */
    for (i = 0; i < n; i++)
    {   const TgMigration *g = tg_model_view(ms[i])->mig;

        if (!g)
            continue;
        for (j = 0; j < n && j < g->nsoups; j++)
            if (g->sent[j] >= a->prev_sent[i][j])
            {   if (g->sent[j] != a->prev_sent[i][j])
                    a->flow[i * n + j] = (double)(g->sent[j] -
                        a->prev_sent[i][j]);
                a->prev_sent[i][j] = g->sent[j];
            }
    }
    tg_matrix_view_set(TG_MATRIX_VIEW(a->matrix), n, a->flow, a->focus);
}

static void soup_label(SoupEntry *e)
{   const TgStats *s = tg_model_view(e->m)->stats;
    const TgMigration *g = tg_model_view(e->m)->mig;
    char *t;

    float rgb[3];
    char dot[96];

    tg_soup_color((uint32_t)e->index, rgb);
    g_snprintf(dot, sizeof dot, "<span foreground=\"#%02x%02x%02x\">●</span>"
        " <b>soup %d</b>", (int)(rgb[0] * 255), (int)(rgb[1] * 255),
        (int)(rgb[2] * 255), e->index);
    if (s)
        t = g_strdup_printf("%s  %u cells · %u genotypes · mean size %u · "
            "epoch %u · %.1f MIPS", dot, s->ncells, s->ngeno, s->avgsize,
            g ? g->epoch : 0, tg_model_rate(e->m));
    else
        t = g_strdup_printf("%s  %s", dot,
            tg_model_is_live(e->m) ? "connecting" : "waiting");
    gtk_label_set_markup(GTK_LABEL(e->label), t);
    g_free(t);
}

/* B5: every soup's next round starts together, once all have answered,
 * so that the overview shows one moment of the run */
static gboolean sync_watchdog(void *data);

static gboolean sync_round(void *data)
{   App *a = data;
    guint i;

    a->sync_timer = 0;
    if (a->sync_watch)
        g_source_remove(a->sync_watch);
    a->sync_watch = a->soups ? g_timeout_add(3000, sync_watchdog, a) : 0;
    if (a->soups && !a->frozen)
        multi_overview(a);
    if (a->soups)
        for (i = 0; i < a->soups->len; i++)
            tg_model_round(((SoupEntry *)g_ptr_array_index(a->soups, i))->m);
    return G_SOURCE_REMOVE;
}

/* a soup that has not answered in 3 s (a lost reply) does not hold the
 * others back for ever */
static gboolean sync_watchdog(void *data)
{   App *a = data;
    guint i;

    a->sync_watch = 0;
    if (!a->soups || a->sync_timer)
        return G_SOURCE_REMOVE;
    for (i = 0; i < a->soups->len; i++)
        tg_model_round_abandon(
            ((SoupEntry *)g_ptr_array_index(a->soups, i))->m);
    sync_round(a);
    return G_SOURCE_REMOVE;
}

static void sync_check(App *a)
{   guint i;

    if (!a->soups || a->sync_timer)
        return;
    for (i = 0; i < a->soups->len; i++)
    {   TgModel *m = ((SoupEntry *)g_ptr_array_index(a->soups, i))->m;
        if (tg_model_is_live(m) && tg_model_round_busy(m))
            return;
    }
    a->sync_timer = g_timeout_add(100, sync_round, a);
}

static void on_soup_model(TgModel *m, unsigned what, void *data)
{   SoupEntry *e = data;
    App *a = e->a;

    if (what & TG_CHANGED_ROUND)
        sync_check(a);
    if (a->frozen)
        return;
    if (what & TG_CHANGED_FRAME)
    {   tg_soup_view_set(TG_SOUP_VIEW(e->map), tg_model_view(m), a->mode,
            e->index == a->focus && a->selected.size ? &a->selected :
            nullptr);
        soup_label(e);
    }
    if (e->index == a->focus)
        on_model(m, what, a);
    else if (what & TG_CHANGED_STATE)
        soup_label(e);
}

static void soup_flush(void *data)
{   SoupEntry *e = data;
    unsigned what = e->pend;

    e->pend = 0;
    e->pend_timer = 0;
    on_soup_model(e->m, what, e);
}

/* the callback of a soup's model: live, changes are shown at most every
 * LIVE_MS (on_live) */
static void on_soup_live(TgModel *m, unsigned what, void *data)
{   SoupEntry *e = data;

    if (!tg_model_is_live(m) || e->a->frozen)
    {   on_soup_model(m, what, e);
        return;
    }
    e->pend |= what;
    if (!e->pend_timer)
        e->pend_timer = g_timeout_add_once(LIVE_MS, soup_flush, e);
}

static void focus_soup(App *a, int i)
{   SoupEntry *e;

    if (!a->soups || i < 0 || i >= (int)a->soups->len)
        return;
    a->focus = i;
    e = g_ptr_array_index(a->soups, i);
    a->model = e->m;
    a->selected.size = 0;
    adw_window_title_set_title(a->title, "Tierra");
    on_model(a->model, TG_CHANGED_FRAME | TG_CHANGED_STATE, a);
    multi_overview(a);
    {   char *t = g_strdup_printf("Showing soup %d", i);
        toast(a, t);
        g_free(t);
    }
}

static void on_soup_pick(const TgKey *k, void *data)
{   SoupEntry *e = data;
    App *a = e->a;

    if (e->index != a->focus)
        focus_soup(a, e->index);
    on_pick(k, a);
}

static void leave_multi(App *a)
{   if (!a->soups)
        return;
    {   GtkWidget *c;

        while ((c = gtk_widget_get_first_child(a->soups_grid)))
            gtk_grid_remove(GTK_GRID(a->soups_grid), c);
    }
    g_clear_pointer(&a->soups, g_ptr_array_unref);
    if (a->sync_timer)
    {   g_source_remove(a->sync_timer);
        a->sync_timer = 0;
    }
    if (a->sync_watch)
    {   g_source_remove(a->sync_watch);
        a->sync_watch = 0;
    }
    a->model = a->single_model;
    a->focus = 0;
    memset(a->prev_sent, 0, sizeof a->prev_sent);
    memset(a->flow, 0, sizeof a->flow);
    tg_agora_view_set(TG_AGORA_VIEW(a->agora), nullptr, 0);
    gtk_widget_set_visible(a->left_switcher, false);
    adw_view_stack_set_visible_child_name(ADW_VIEW_STACK(a->left_stack),
        "soup");
}

/* try to connect every soup that is not connected yet; true when all are */
static bool multi_connect_all(App *a)
{   bool all = true;
    guint i;

    for (i = 0; i < a->soups->len; i++)
    {   SoupEntry *e = g_ptr_array_index(a->soups, i);

        if (tg_model_is_live(e->m) || !e->sock)
            continue;
        if (g_file_test(e->sock, G_FILE_TEST_EXISTS) &&
            tg_model_connect(e->m, e->sock, nullptr))
        {   tg_model_set_multi(e->m, true);
            soup_label(e);
        }
        else
            all = false;
    }
    return all;
}

static gboolean multi_tick(void *data)
{   App *a = data;

    if (!a->soups || multi_connect_all(a) || ++a->multi_tries > 200)
    {   a->multi_timer = 0;
        if (a->soups && a->multi_tries > 200)
            toast(a, "Not every soup opened its observer socket");
        return G_SOURCE_REMOVE;
    }
    return G_SOURCE_CONTINUE;
}

/* open a multi-soup run from its soups.list (tierra-multi) */
static bool open_multi(App *a, const char *list)
{   char *text = nullptr, **lines;
    int i, n = 0;

    if (!g_file_get_contents(list, &text, nullptr, nullptr))
        return false;
    leave_multi(a);
    tg_model_disconnect(a->single_model);
    a->soups = g_ptr_array_new_with_free_func(soup_entry_free);
    lines = g_strsplit(text, "\n", -1);
    for (i = 0; lines[i] && n < TG_MAXSOUPS; i++)
    {   char **f = g_strsplit(lines[i], "\t", 3);
        SoupEntry *e;

        if (g_strv_length(f) == 3)
        {   e = g_new0(SoupEntry, 1);
            e->a = a;
            e->index = n++;
            e->m = tg_model_new(on_soup_live, e);
            tg_model_set_multi(e->m, true);
            tg_model_set_manual(e->m, true);
            tg_model_set_map_every(e->m, a->map_every);
            e->sock = strcmp(f[2], "-") ? g_strdup(f[2]) : nullptr;
            e->box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
            e->label = gtk_label_new(nullptr);
            gtk_label_set_xalign(GTK_LABEL(e->label), 0);
            gtk_label_set_ellipsize(GTK_LABEL(e->label),
                PANGO_ELLIPSIZE_END);
            gtk_widget_add_css_class(e->label, "numeric");
            e->map = tg_soup_view_new();
            tg_soup_view_set_ram_model(TG_SOUP_VIEW(e->map), e->m);
            tg_soup_view_on_pick(TG_SOUP_VIEW(e->map), on_soup_pick, e);
            gtk_box_append(GTK_BOX(e->box), e->label);
            gtk_box_append(GTK_BOX(e->box), e->map);
            g_ptr_array_add(a->soups, e);
            soup_label(e);
        }
        g_strfreev(f);
    }
    g_strfreev(lines);
    g_free(text);
    if (!n)
    {   leave_multi(a);
        toast(a, "That soups.list names no soup");
        return false;
    }
    /* the maps in a grid that fills the page: up to 3 in a row, then two
     * rows, then rows of four */
    {   int cols = n <= 3 ? n : n <= 8 ? (n + 1) / 2 : 4;

        if (cols > 4)
            cols = 4;
        for (i = 0; i < n; i++)
            gtk_grid_attach(GTK_GRID(a->soups_grid), ((SoupEntry *)
                g_ptr_array_index(a->soups, i))->box, i % cols, i / cols,
                1, 1);
    }
    a->focus = 0;
    a->model = ((SoupEntry *)g_ptr_array_index(a->soups, 0))->m;
    a->selected.size = 0;
    gtk_widget_set_visible(a->left_switcher, true);
    adw_view_stack_set_visible_child_name(ADW_VIEW_STACK(a->left_stack),
        "soups");
    a->multi_tries = 0;
    if (!multi_connect_all(a) && !a->multi_timer)
        a->multi_timer = g_timeout_add(100, multi_tick, a);
    on_model(a->model, TG_CHANGED_STATE, a);
    return true;
}

static gboolean multi_list_tick(void *data)
{   App *a = data;

    if (a->multi_list && g_file_test(a->multi_list, G_FILE_TEST_EXISTS))
    {   char *l = a->multi_list;

        a->multi_list = nullptr;
        open_multi(a, l);
        g_free(l);
        return G_SOURCE_REMOVE;
    }
    if (!a->sim || ++a->multi_tries > 200)
    {   g_clear_pointer(&a->multi_list, g_free);
        toast(a, "tierra-multi did not start; see multi.out in its "
            "directory");
        return G_SOURCE_REMOVE;
    }
    return G_SOURCE_CONTINUE;
}

/* ---- sources ---- */

static void replay_setup(App *a)
{   uint32_t n = tg_model_ninstants(a->model);

    a->updating = true;
    gtk_range_set_range(GTK_RANGE(a->scale), 0, n > 1 ? n - 1 : 1);
    gtk_range_set_value(GTK_RANGE(a->scale), n ? n - 1 : 0);
    a->updating = false;
}

/* the arg program, to read genebank archives */
static char *find_arg(void)
{   const char *env = g_getenv("TIERRA_ARG");
    char *self, *dir, *p;

    if (env && *env)
        return g_strdup(env);
    if ((self = g_file_read_link("/proc/self/exe", nullptr)))
    {   dir = g_path_get_dirname(self);
        g_free(self);
        p = g_build_filename(dir, "arg", nullptr);
        if (g_file_test(p, G_FILE_TEST_IS_EXECUTABLE))
        {   g_free(dir);
            return p;
        }
        g_free(p);
        p = g_build_filename(dir, "..", "tierra", "arg", nullptr);
        g_free(dir);
        if (g_file_test(p, G_FILE_TEST_IS_EXECUTABLE))
            return p;
        g_free(p);
    }
    return g_find_program_in_path("arg");
}

static void open_file(App *a, const char *path)
{   GError *err = nullptr;

    leave_multi(a);
    a->selected.size = 0;
    if (g_str_has_suffix(path, "soups.list"))
    {   if (!open_multi(a, path))
            toast(a, "Cannot read that soups.list");
        return;
    }
    if (g_file_test(path, G_FILE_TEST_IS_DIR))
    {   char *arg = find_arg();

        if (!arg)
            toast(a, "arg not found: set TIERRA_ARG");
        else if (!tg_model_open_genebank(a->model, path, arg, &err))
        {   toast(a, err->message);
            g_error_free(err);
        }
        else
            on_model(a->model, TG_CHANGED_FRAME | TG_CHANGED_STATE, a);
        g_free(arg);
        return;
    }
    if (!tg_model_open_recording(a->model, path, &err))
    {   toast(a, err->message);
        g_error_free(err);
        return;
    }
    replay_setup(a);
    on_model(a->model, TG_CHANGED_FRAME | TG_CHANGED_STATE, a);
}

static void connect_to(App *a, const char *path)
{   char *p = path ? g_strdup(path) : tg_model_find_socket();
    GError *err = nullptr;

    if (a->soups && (!path || !a->sim_sock || strcmp(path, a->sim_sock)))
        leave_multi(a);
    if (!p)
    {   toast(a, "No single simulator socket in $XDG_RUNTIME_DIR/tierra/: "
            "start one with tierra si --observe");
        return;
    }
    a->selected.size = 0;
    if (!tg_model_connect(a->model, p, &err))
    {   char *msg = g_strdup_printf("Cannot connect to %s: %s", p,
            err->message);
        toast(a, msg);
        g_free(msg);
        g_error_free(err);
    }
    g_free(p);
    on_model(a->model, TG_CHANGED_STATE, a);
}

static void on_open_done(GObject *src, GAsyncResult *res, void *data)
{   GFile *f = gtk_file_dialog_open_finish(GTK_FILE_DIALOG(src), res,
        nullptr);

    if (f)
    {   char *p = g_file_get_path(f);
        open_file(data, p);
        g_free(p);
        g_object_unref(f);
    }
}

static void on_open(GtkButton *b, void *data)
{   App *a = data;
    GtkFileDialog *d = gtk_file_dialog_new();

    (void)b;
    gtk_file_dialog_set_title(d, "Open an observer recording");
    gtk_file_dialog_open(d, a->win, nullptr, on_open_done, a);
    g_object_unref(d);
}

static void on_folder_done(GObject *src, GAsyncResult *res, void *data)
{   GFile *f = gtk_file_dialog_select_folder_finish(GTK_FILE_DIALOG(src),
        res, nullptr);

    if (f)
    {   char *p = g_file_get_path(f);
        open_file(data, p);
        g_free(p);
        g_object_unref(f);
    }
}

static void on_open_folder(GtkButton *b, void *data)
{   App *a = data;
    GtkFileDialog *d = gtk_file_dialog_new();

    (void)b;
    gtk_file_dialog_set_title(d, "Open the genebank directory of a run");
    gtk_file_dialog_select_folder(d, a->win, nullptr, on_folder_done, a);
    g_object_unref(d);
}

static void on_connect(GtkButton *b, void *data)
{   (void)b;
    connect_to(data, nullptr);
}

static void on_pause(GtkButton *b, void *data)
{   App *a = data;

    (void)b;
    if (tg_model_is_paused(a->model))
        tg_model_resume(a->model);
    else
        tg_model_pause(a->model);
}

static void on_step(GtkButton *b, void *data)
{   (void)b;
    tg_model_step(((App *)data)->model, 1000000);
}

static void on_rate(GObject *o, GParamSpec *ps, void *data)
{   App *a = data;
    static const uint32_t every[] = { 1, 3, 10 };
    guint s = gtk_drop_down_get_selected(GTK_DROP_DOWN(o)), i;

    (void)ps;
    a->map_every = every[s < 3 ? s : 1];
    tg_model_set_map_every(a->single_model, a->map_every);
    if (a->soups)
        for (i = 0; i < a->soups->len; i++)
            tg_model_set_map_every(
                ((SoupEntry *)g_ptr_array_index(a->soups, i))->m,
                a->map_every);
}

static void on_mode(GObject *o, GParamSpec *ps, void *data)
{   App *a = data;

    (void)ps;
    switch (gtk_drop_down_get_selected(GTK_DROP_DOWN(o)))
    {   case 1: a->mode = TG_COLOR_SIZE; break;
        case 2: a->mode = TG_COLOR_TASKS; break;
        case 3: a->mode = TG_COLOR_COLONIES; break;
        default: a->mode = TG_COLOR_GENOTYPE; break;
    }
    tg_soup_view_set(TG_SOUP_VIEW(a->soup), tg_model_view(a->model),
        a->mode, a->selected.size ? &a->selected : nullptr);
}

static void on_scale(GtkRange *r, void *data)
{   App *a = data;

    if (!a->updating)
        tg_model_seek(a->model, (uint32_t)gtk_range_get_value(r));
}

static gboolean play_tick(void *data)
{   App *a = data;
    uint32_t p = tg_model_position(a->model) + 1;

    if (p >= tg_model_ninstants(a->model))
    {   a->play_timer = 0;
        gtk_button_set_icon_name(GTK_BUTTON(a->play_btn),
            "media-playback-start-symbolic");
        return G_SOURCE_REMOVE;
    }
    tg_model_seek(a->model, p);
    return G_SOURCE_CONTINUE;
}

static void on_play(GtkButton *b, void *data)
{   App *a = data;

    if (a->play_timer)
    {   g_source_remove(a->play_timer);
        a->play_timer = 0;
        gtk_button_set_icon_name(b, "media-playback-start-symbolic");
        return;
    }
    if (tg_model_position(a->model) + 1 >= tg_model_ninstants(a->model))
        tg_model_seek(a->model, 0);
    a->play_timer = g_timeout_add(100, play_tick, a);
    gtk_button_set_icon_name(b, "media-playback-pause-symbolic");
}

/* ---- running a simulator from the GUI ---- */

typedef struct
{   const char *id;              /* a case of ref/cases.tsv */
    const char *label;
} Template;

static const Template templates[] = {
    { "R0-a", "si0: 0080aaa, the 80-instruction ancestor (set 0)" },
    { "R1-si1", "si1: 0095aaa (instruction set 1)" },
    { "R1-si2", "si2: 0094aaa (instruction set 2)" },
    { "R1-si3", "si3: 0082aaa (instruction set 3)" },
    { "R1-si8", "si8: 0082aaa (instruction set 3)" },
    { "net", "Network: 0960aad, Ray's network ancestor (several soups)" },
};

/* the directory of this program */
static char *self_dir(void)
{   char *self = g_file_read_link("/proc/self/exe", nullptr), *d;

    if (!self)
        return nullptr;
    d = g_path_get_dirname(self);
    g_free(self);
    return d;
}

/* the Tierra tree: $TIERRA_ROOT, or three levels above build/X/gui */
static char *tierra_root(void)
{   const char *env = g_getenv("TIERRA_ROOT");
    char *d, *r, *t;

    if (env && *env)
        return g_strdup(env);
    if (!(d = self_dir()))
        return nullptr;
    r = g_canonicalize_filename("../../..", d);
    g_free(d);
    t = g_build_filename(r, "tools", "ref-setup", nullptr);
    if (!g_file_test(t, G_FILE_TEST_IS_EXECUTABLE))
        g_clear_pointer(&r, g_free);
    g_free(t);
    return r;
}

/* a simulator program built next to this one, or on the PATH */
static char *sim_program(const char *name)
{   char *d = self_dir(), *p = d ? g_build_filename(d, "..", "tierra", name,
        nullptr) : nullptr;

    g_free(d);
    if (p && g_file_test(p, G_FILE_TEST_IS_EXECUTABLE))
        return p;
    g_free(p);
    return g_find_program_in_path(name);
}

static void sim_exited(GObject *src, GAsyncResult *res, void *data)
{   App *a = data;
    GSubprocess *p = G_SUBPROCESS(src);

    g_subprocess_wait_finish(p, res, nullptr);
    if (a->sim == p)
    {   g_clear_object(&a->sim);
        toast(a, "The simulator has ended");
        stats_update(a);
    }
}

static gboolean sim_connect_tick(void *data)
{   App *a = data;

    if (a->sim_sock && g_file_test(a->sim_sock, G_FILE_TEST_EXISTS))
    {   a->conn_timer = 0;
        connect_to(a, a->sim_sock);
        return G_SOURCE_REMOVE;
    }
    if (!a->sim || ++a->conn_tries > 150)
    {   a->conn_timer = 0;
        toast(a, "The new simulator did not open its socket; see run.out "
            "in its directory");
        return G_SOURCE_REMOVE;
    }
    return G_SOURCE_CONTINUE;
}

/* stop the simulator this GUI started, if any */
static void sim_stop(App *a)
{   if (!a->sim)
        return;
    if (a->soups)
    {   /* one quit stops every soup; to every soup, in case one is lost */
        bool any = false;

        for (guint i = 0; i < a->soups->len; i++)
        {   TgModel *m = ((SoupEntry *)g_ptr_array_index(a->soups, i))->m;

            if (tg_model_is_live(m))
            {   tg_model_quit(m);
                any = true;
            }
        }
        if (!any)
            g_subprocess_send_signal(a->sim, SIGTERM);
    }
    else if (tg_model_is_live(a->model) && a->sim_sock &&
        !g_strcmp0(tg_model_source(a->model), a->sim_sock))
        tg_model_quit(a->model);         /* saves, then exits */
    else
        g_subprocess_send_signal(a->sim, SIGTERM);
}

static void start_run(App *a, const char *case_id, uint32_t seed)
{   char *root = tierra_root(), *tierra = sim_program("tierra"),
        *arg = sim_program("arg"), *dir = nullptr, *si = nullptr,
        *text = nullptr, *stamp = nullptr, *setup, *opt;
    GDateTime *now = g_date_time_new_now_local();
    GError *err = nullptr;
    GSubprocessLauncher *l = nullptr;
    GSubprocess *p;
    GRegex *re;

    if (!root || !tierra || !arg)
    {   toast(a, "Cannot find the Tierra tree or its programs; set "
            "TIERRA_ROOT");
        goto out;
    }
    if (a->sim)
    {   sim_stop(a);
        g_clear_object(&a->sim);     /* its wait still holds it */
    }
    leave_multi(a);
    stamp = g_date_time_format(now, "%Y%m%d-%H%M%S");
    dir = g_build_filename(root, "runs", "live", stamp, nullptr);
    {   char *parent = g_path_get_dirname(dir);
        g_mkdir_with_parents(parent, 0755);
        g_free(parent);
    }
    /* the soup: a reference case set up by tools/ref-setup */
    setup = g_build_filename(root, "tools", "ref-setup", nullptr);
    p = g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_SILENCE, &err, setup,
        "-a", arg, case_id, dir, nullptr);
    g_free(setup);
    if (!p || !g_subprocess_wait_check(p, nullptr, &err))
    {   toast(a, err ? err->message : "tools/ref-setup failed");
        g_clear_error(&err);
        g_clear_object(&p);
        goto out;
    }
    g_object_unref(p);
    /* run until stopped, with this seed */
    si = g_build_filename(dir, "si", nullptr);
    if (g_file_get_contents(si, &text, nullptr, nullptr))
    {   char *t2, seedline[64];

        re = g_regex_new("^alive = .*$", G_REGEX_MULTILINE, 0, nullptr);
        t2 = g_regex_replace_literal(re, text, -1, 0,
            "alive = 0   run until stopped (tierra-gui)", 0, nullptr);
        g_regex_unref(re);
        g_snprintf(seedline, sizeof seedline, "seed = %u", seed);
        re = g_regex_new("^seed = .*$", G_REGEX_MULTILINE, 0, nullptr);
        g_free(text);
        text = g_regex_replace_literal(re, t2, -1, 0, seedline, 0, nullptr);
        g_regex_unref(re);
        g_free(t2);
        g_file_set_contents(si, text, -1, nullptr);
    }
    /* the simulator, with the observer */
    g_free(a->sim_sock);
    a->sim_sock = g_build_filename(dir, "observe.sock", nullptr);
    opt = g_strdup_printf("--observe=%s", a->sim_sock);
    l = g_subprocess_launcher_new(G_SUBPROCESS_FLAGS_STDERR_MERGE);
    g_subprocess_launcher_set_cwd(l, dir);
    g_subprocess_launcher_setenv(l, "HOSTNAME", "localhost", true);
    g_subprocess_launcher_set_stdin_file_path(l, "/dev/null");
    {   char *out = g_build_filename(dir, "run.out", nullptr);
        g_subprocess_launcher_set_stdout_file_path(l, out);
        g_free(out);
    }
    p = g_subprocess_launcher_spawn(l, &err, tierra, "si", opt, nullptr);
    g_free(opt);
    if (!p)
    {   toast(a, err->message);
        g_clear_error(&err);
        goto out;
    }
    a->sim = p;
    g_subprocess_wait_async(p, nullptr, sim_exited, a);
    a->conn_tries = 0;
    if (!a->conn_timer)
        a->conn_timer = g_timeout_add(100, sim_connect_tick, a);
    {   char *msg = g_strdup_printf("New run in runs/live/%s (seed %u)",
            stamp, seed);
        toast(a, msg);
        g_free(msg);
    }
out:
    if (l)
        g_object_unref(l);
    g_date_time_unref(now);
    g_free(root);
    g_free(tierra);
    g_free(arg);
    g_free(dir);
    g_free(si);
    g_free(text);
    g_free(stamp);
    stats_update(a);
}

/* a multi-soup run: soups copies of a setup, run by tierra-multi */
static void start_multi(App *a, const char *case_id, bool net, int soups,
    uint32_t seed, int migrate, bool full)
{   char *root = tierra_root(), *multi = sim_program("tierra-multi"),
        *arg = sim_program("arg"), *dir = nullptr, *stamp = nullptr,
        *conf = nullptr;
    GDateTime *now = g_date_time_new_now_local();
    GString *c = g_string_new(nullptr);
    GError *err = nullptr;
    GSubprocessLauncher *l = nullptr;
    GSubprocess *p;
    int i;

    if (!root || !multi || !arg)
    {   toast(a, "Cannot find the Tierra tree or tierra-multi; set "
            "TIERRA_ROOT");
        goto out;
    }
    if (a->sim)
    {   sim_stop(a);
        g_clear_object(&a->sim);
    }
    leave_multi(a);
    stamp = g_date_time_format(now, "%Y%m%d-%H%M%S");
    dir = g_build_filename(root, "runs", "live", stamp, nullptr);
    g_mkdir_with_parents(dir, 0755);
    for (i = 0; i < soups; i++)
    {   char *sd = g_strdup_printf("%s/s%d", dir, i),
            *tool = g_build_filename(root, "tools",
                net ? "net-setup" : "ref-setup", nullptr);

        p = net ? g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_SILENCE, &err,
                tool, "-a", arg, sd, nullptr)
            : g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_SILENCE, &err,
                tool, "-a", arg, case_id, sd, nullptr);
        g_free(tool);
        g_free(sd);
        if (!p || !g_subprocess_wait_check(p, nullptr, &err))
        {   toast(a, err ? err->message : "setting a soup up failed");
            g_clear_error(&err);
            g_clear_object(&p);
            goto out;
        }
        g_object_unref(p);
    }
    g_string_append_printf(c, "# written by tierra-gui\nseed %u\n"
        "epochs 4000000000\nbudget 10000\nmigrate %d\ntopology %s\n"
        "observe\n%s", seed, migrate, full ? "full" : "ring",
        net ? "netdivide\n" : "");
    for (i = 0; i < soups; i++)
        g_string_append_printf(c, "soup s%d\n", i);
    conf = g_build_filename(dir, "multi.conf", nullptr);
    g_file_set_contents(conf, c->str, -1, nullptr);
    l = g_subprocess_launcher_new(G_SUBPROCESS_FLAGS_STDERR_MERGE);
    g_subprocess_launcher_set_cwd(l, dir);
    g_subprocess_launcher_set_stdin_file_path(l, "/dev/null");
    {   char *out = g_build_filename(dir, "multi.out", nullptr);
        g_subprocess_launcher_set_stdout_file_path(l, out);
        g_free(out);
    }
    if (!(p = g_subprocess_launcher_spawn(l, &err, multi, conf, nullptr)))
    {   toast(a, err->message);
        g_clear_error(&err);
        goto out;
    }
    a->sim = p;
    g_subprocess_wait_async(p, nullptr, sim_exited, a);
    g_clear_pointer(&a->sim_sock, g_free);
    g_free(a->multi_list);
    a->multi_list = g_build_filename(dir, "soups.list", nullptr);
    a->multi_tries = 0;
    g_timeout_add(100, multi_list_tick, a);
    {   char *msg = g_strdup_printf("New run of %d soups in runs/live/%s "
            "(seed %u)", soups, stamp, seed);
        toast(a, msg);
        g_free(msg);
    }
out:
    if (l)
        g_object_unref(l);
    g_string_free(c, true);
    g_date_time_unref(now);
    g_free(root);
    g_free(multi);
    g_free(arg);
    g_free(dir);
    g_free(stamp);
    g_free(conf);
    stats_update(a);
}

typedef struct
{   App *a;
    AdwDialog *dlg;
    AdwComboRow *tmpl;
    AdwSpinRow *seed;
    AdwSpinRow *soups;
    AdwSpinRow *migrate;
    AdwComboRow *topology;
} NewRun;

static void newrun_start(GtkButton *b, void *data)
{   NewRun *n = data;
    guint t = adw_combo_row_get_selected(n->tmpl);
    int soups = (int)adw_spin_row_get_value(n->soups);
    uint32_t seed = (uint32_t)adw_spin_row_get_value(n->seed);
    bool net;

    (void)b;
    if (t < G_N_ELEMENTS(templates))
    {   net = !strcmp(templates[t].id, "net");
        if (soups > 1 || net)
            start_multi(n->a, templates[t].id, net, soups < 1 ? 1 : soups,
                seed, net ? 0 : (int)adw_spin_row_get_value(n->migrate),
                adw_combo_row_get_selected(n->topology) == 1);
        else
            start_run(n->a, templates[t].id, seed);
    }
    adw_dialog_close(n->dlg);
}

static void on_new_run(GtkButton *b, void *data)
{   App *a = data;
    NewRun *n = g_new0(NewRun, 1);
    GtkWidget *tv = adw_toolbar_view_new(), *hb = adw_header_bar_new(),
        *page = adw_preferences_page_new(), *grp = adw_preferences_group_new(),
        *start = gtk_button_new_with_label("Start");
    GtkStringList *names = gtk_string_list_new(nullptr);
    size_t i;

    (void)b;
    n->a = a;
    n->dlg = adw_dialog_new();
    adw_dialog_set_title(n->dlg, "New run");
    adw_dialog_set_content_width(n->dlg, 520);
    for (i = 0; i < G_N_ELEMENTS(templates); i++)
        gtk_string_list_append(names, templates[i].label);
    n->tmpl = ADW_COMBO_ROW(adw_combo_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(n->tmpl),
        "Starting soup");
    adw_combo_row_set_model(n->tmpl, G_LIST_MODEL(names));
    n->seed = ADW_SPIN_ROW(adw_spin_row_new_with_range(1, 2147483647, 1));
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(n->seed), "Seed");
    adw_action_row_set_subtitle(ADW_ACTION_ROW(n->seed),
        "The same seed gives the same run");
    adw_spin_row_set_value(n->seed, (double)g_random_int_range(1, 2147483647));
    adw_preferences_group_set_description(ADW_PREFERENCES_GROUP(grp),
        "The simulator runs in its own directory under runs/live/ until you "
        "stop it, and the window follows it live.");
    adw_preferences_group_add(ADW_PREFERENCES_GROUP(grp), GTK_WIDGET(n->tmpl));
    adw_preferences_group_add(ADW_PREFERENCES_GROUP(grp), GTK_WIDGET(n->seed));
    n->soups = ADW_SPIN_ROW(adw_spin_row_new_with_range(1, 8, 1));
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(n->soups), "Soups");
    adw_action_row_set_subtitle(ADW_ACTION_ROW(n->soups),
        "More than one: soups side by side that exchange creatures");
    adw_spin_row_set_value(n->soups, 1);
    n->migrate = ADW_SPIN_ROW(adw_spin_row_new_with_range(0, 100000, 10));
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(n->migrate),
        "Migration: 1 daughter in");
    adw_action_row_set_subtitle(ADW_ACTION_ROW(n->migrate),
        "Island model; 0 = none. The network ancestor ships its own");
    adw_spin_row_set_value(n->migrate, 50);
    {   GtkStringList *tl = gtk_string_list_new(nullptr);

        gtk_string_list_append(tl, "Ring: each soup sends to the next");
        gtk_string_list_append(tl, "Full: every soup sends to every other");
        n->topology = ADW_COMBO_ROW(adw_combo_row_new());
        adw_preferences_row_set_title(ADW_PREFERENCES_ROW(n->topology),
            "Topology");
        adw_combo_row_set_model(n->topology, G_LIST_MODEL(tl));
        adw_combo_row_set_selected(n->topology, 1);
    }
    adw_preferences_group_add(ADW_PREFERENCES_GROUP(grp),
        GTK_WIDGET(n->soups));
    adw_preferences_group_add(ADW_PREFERENCES_GROUP(grp),
        GTK_WIDGET(n->migrate));
    adw_preferences_group_add(ADW_PREFERENCES_GROUP(grp),
        GTK_WIDGET(n->topology));
    adw_preferences_page_add(ADW_PREFERENCES_PAGE(page),
        ADW_PREFERENCES_GROUP(grp));
    gtk_widget_add_css_class(start, "suggested-action");
    g_signal_connect(start, "clicked", G_CALLBACK(newrun_start), n);
    adw_header_bar_pack_end(ADW_HEADER_BAR(hb), start);
    adw_toolbar_view_add_top_bar(ADW_TOOLBAR_VIEW(tv), hb);
    adw_toolbar_view_set_content(ADW_TOOLBAR_VIEW(tv), page);
    adw_dialog_set_child(n->dlg, tv);
    g_object_set_data_full(G_OBJECT(n->dlg), "newrun", n, g_free);
    adw_dialog_present(n->dlg, GTK_WIDGET(a->win));
}

static void on_stop(GtkButton *b, void *data)
{   App *a = data;

    (void)b;
    if (tg_model_is_live(a->model))
    {   tg_model_quit(a->model);
        toast(a, "The simulator saves the soup and stops");
    }
    else if (a->sim)
        g_subprocess_send_signal(a->sim, SIGTERM);
}

static void on_save(GtkButton *b, void *data)
{   App *a = data;
    guint i;

    (void)b;
    if (a->soups)
        for (i = 0; i < a->soups->len; i++)
            tg_model_save(((SoupEntry *)g_ptr_array_index(a->soups, i))->m);
    else
        tg_model_save(a->model);
    toast(a, "The simulator saves the soup (soup_out, core_out)");
}

/* ---- the Parameters dialog ---- */

typedef struct
{   const char *group;
    const char *names[8];
} ParamGroup;

static const ParamGroup param_groups[] = {
    { "Mutation", { "GenPerBkgMut", "GenPerMovMut", "GenPerDivMut",
        "GenPerFlaw", "MutBitProp" } },
    { "Time slicing", { "SliceSize", "SizDepSlice", "SlicePow",
        "SlicRanFrac", "SlicFixFrac" } },
    { "Reaper and memory", { "ReapRndProp", "MalMode", "MalTol",
        "MinCellSize", "LazyTol", "DropDead" } },
    { "Genebank and saving", { "GeneBnker", "SaveFreq" } },
};

/* show the values the simulator sent, where the field is not edited */
static void params_refresh(App *a)
{   GHashTableIter it;
    void *k, *v;

    if (!a->params)
        return;
    g_hash_table_iter_init(&it, a->param_rows);
    while (g_hash_table_iter_next(&it, &k, &v))
    {   const char *val = tg_model_var(a->model, k);
        const char *shown = g_object_get_data(v, "shown");
        const char *text = gtk_editable_get_text(GTK_EDITABLE(v));

        if (val && (!shown || !strcmp(text, shown)))
        {   gtk_editable_set_text(GTK_EDITABLE(v), val);
            g_object_set_data_full(v, "shown", g_strdup(val), g_free);
        }
    }
}

static void params_query(App *a)
{   size_t g, i;

    for (g = 0; g < G_N_ELEMENTS(param_groups); g++)
        for (i = 0; param_groups[g].names[i]; i++)
            tg_model_query_var(a->model, param_groups[g].names[i]);
}

static void params_apply(GtkButton *b, void *data)
{   App *a = data;
    GHashTableIter it;
    void *k, *v;
    int n = 0;

    (void)b;
    g_hash_table_iter_init(&it, a->param_rows);
    while (g_hash_table_iter_next(&it, &k, &v))
    {   const char *shown = g_object_get_data(v, "shown");
        const char *text = gtk_editable_get_text(GTK_EDITABLE(v));

        if (*text && (!shown || strcmp(text, shown)))
        {   char *line = g_strdup_printf("%s = %s", (const char *)k, text);
            tg_model_set_var(a->model, line);
            g_free(line);
            n++;
        }
    }
    {   const char *other = gtk_editable_get_text(
            GTK_EDITABLE(a->param_other));

        if (*other)
        {   tg_model_set_var(a->model, other);
            gtk_editable_set_text(GTK_EDITABLE(a->param_other), "");
            n++;
        }
    }
    if (n)
    {   char *msg = g_strdup_printf("%d change%s sent; the simulator logs "
            "each in tierra.log", n, n == 1 ? "" : "s");
        toast(a, msg);
        g_free(msg);
        g_hash_table_iter_init(&it, a->param_rows);
        while (g_hash_table_iter_next(&it, &k, &v))
            g_object_set_data(v, "shown", nullptr);
        params_query(a);
    }
}

static void params_closed(AdwDialog *d, void *data)
{   App *a = data;

    (void)d;
    a->params = nullptr;
    g_clear_pointer(&a->param_rows, g_hash_table_unref);
}

static void on_params(GtkButton *b, void *data)
{   App *a = data;
    GtkWidget *tv = adw_toolbar_view_new(), *hb = adw_header_bar_new(),
        *page = adw_preferences_page_new(),
        *apply = gtk_button_new_with_label("Apply");
    size_t g, i;

    (void)b;
    if (a->params)
        return;
    a->params = adw_dialog_new();
    adw_dialog_set_title(a->params, "Parameters");
    adw_dialog_set_content_width(a->params, 480);
    adw_dialog_set_content_height(a->params, 640);
    a->param_rows = g_hash_table_new(g_str_hash, g_str_equal);
    for (g = 0; g < G_N_ELEMENTS(param_groups); g++)
    {   GtkWidget *grp = adw_preferences_group_new();

        adw_preferences_group_set_title(ADW_PREFERENCES_GROUP(grp),
            param_groups[g].group);
        for (i = 0; param_groups[g].names[i]; i++)
        {   GtkWidget *row = adw_entry_row_new();

            adw_preferences_row_set_title(ADW_PREFERENCES_ROW(row),
                param_groups[g].names[i]);
            adw_preferences_group_add(ADW_PREFERENCES_GROUP(grp), row);
            g_hash_table_insert(a->param_rows,
                (void *)param_groups[g].names[i], row);
        }
        adw_preferences_page_add(ADW_PREFERENCES_PAGE(page),
            ADW_PREFERENCES_GROUP(grp));
    }
    {   GtkWidget *grp = adw_preferences_group_new();

        adw_preferences_group_set_title(ADW_PREFERENCES_GROUP(grp), "Other");
        adw_preferences_group_set_description(ADW_PREFERENCES_GROUP(grp),
            "Any soup_in variable that may change while running, as in the "
            "si file: Name = value (Tierra.doc lists them).");
        a->param_other = ADW_ENTRY_ROW(adw_entry_row_new());
        adw_preferences_row_set_title(ADW_PREFERENCES_ROW(a->param_other),
            "Name = value");
        adw_preferences_group_add(ADW_PREFERENCES_GROUP(grp),
            GTK_WIDGET(a->param_other));
        adw_preferences_page_add(ADW_PREFERENCES_PAGE(page),
            ADW_PREFERENCES_GROUP(grp));
    }
    gtk_widget_add_css_class(apply, "suggested-action");
    g_signal_connect(apply, "clicked", G_CALLBACK(params_apply), a);
    adw_header_bar_pack_end(ADW_HEADER_BAR(hb), apply);
    adw_toolbar_view_add_top_bar(ADW_TOOLBAR_VIEW(tv), hb);
    adw_toolbar_view_set_content(ADW_TOOLBAR_VIEW(tv), page);
    adw_dialog_set_child(a->params, tv);
    g_signal_connect(a->params, "closed", G_CALLBACK(params_closed), a);
    adw_dialog_present(a->params, GTK_WIDGET(a->win));
    params_query(a);
}

/* a simulator we started ends with us: ask it to save and stop, wait
 * up to 10 s, then terminate it */
static void sim_stop_wait(App *a)
{   gint64 until;

    if (!a->sim)
        return;
    sim_stop(a);
    until = g_get_monotonic_time() + 10 * G_USEC_PER_SEC;
    while (a->sim && g_get_monotonic_time() < until)
        if (!g_main_context_iteration(nullptr, false))
            g_usleep(20000);
    if (a->sim)
        g_subprocess_send_signal(a->sim, SIGTERM);
}

static gboolean on_close_request(GtkWindow *w, void *data)
{   (void)w;
    sim_stop_wait(data);
    return false;
}

/* ---- screenshots, for tests ---- */

static gboolean shot_now(void *data)
{   App *a = data;
    GtkWidget *w = GTK_WIDGET(a->win);
    int W = gtk_widget_get_width(w), H = gtk_widget_get_height(w);
    GdkPaintable *p = gtk_widget_paintable_new(w);
    GtkSnapshot *s = gtk_snapshot_new();
    GskRenderer *r = gsk_cairo_renderer_new();
    GskRenderNode *node;
    GdkTexture *t;

    a->shot_timer = 0;
    gdk_paintable_snapshot(p, s, W, H);
    node = gtk_snapshot_free_to_node(s);
    if (!node && ++a->shot_tries < 20)
    {   /* not drawn yet: try again after the next frame */
        g_object_unref(r);
        g_object_unref(p);
        a->shot_timer = g_timeout_add(200, shot_now, a);
        return G_SOURCE_REMOVE;
    }
    if (!node)
        g_printerr("tierra-gui: nothing to draw for --screenshot (%dx%d)\n",
            W, H);
    else if (!gsk_renderer_realize_for_display(r,
        gtk_widget_get_display(w), nullptr))
        g_printerr("tierra-gui: cannot realize a renderer for "
            "--screenshot\n");
    else
    {   t = gsk_renderer_render_texture(r, node,
            &GRAPHENE_RECT_INIT(0, 0, (float)W, (float)H));
        if (!gdk_texture_save_to_png(t, a->shot_path))
            g_printerr("tierra-gui: cannot write %s\n", a->shot_path);
        g_object_unref(t);
        gsk_renderer_unrealize(r);
    }
    if (node)
        gsk_render_node_unref(node);
    g_object_unref(r);
    g_object_unref(p);
    sim_stop_wait(a);
    g_application_quit(G_APPLICATION(a->app));
    return G_SOURCE_REMOVE;
}

static gboolean open_params_later(void *data)
{   on_params(nullptr, data);
    return G_SOURCE_REMOVE;
}

/* first stop taking new frames, so that the window settles */
static gboolean shot_freeze(void *data)
{   App *a = data;

    a->frozen = true;
    a->shot_timer = g_timeout_add(500, shot_now, a);
    return G_SOURCE_REMOVE;
}

/* ---- the window ---- */

static GtkWidget *genome_pane(App *a, int side)
{   GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    GtkWidget *sw = gtk_scrolled_window_new();
    GtkTextBuffer *b;

    a->glabel[side] = GTK_LABEL(gtk_label_new(""));
    gtk_label_set_xalign(a->glabel[side], 0);
    gtk_widget_add_css_class(GTK_WIDGET(a->glabel[side]), "heading");
    a->gtext[side] = GTK_TEXT_VIEW(gtk_text_view_new());
    gtk_text_view_set_editable(a->gtext[side], false);
    gtk_text_view_set_monospace(a->gtext[side], true);
    gtk_text_view_set_cursor_visible(a->gtext[side], false);
    b = gtk_text_view_get_buffer(a->gtext[side]);
    gtk_text_buffer_create_tag(b, "plain", nullptr);
    gtk_text_buffer_create_tag(b, "template", "foreground", "#3584e4",
        "weight", 700, nullptr);
    gtk_text_buffer_create_tag(b, "target", "foreground", "#e66100",
        "weight", 700, nullptr);
    gtk_text_buffer_create_tag(b, "unmatched", "background", "#c01c2840",
        "paragraph-background", "#c01c2840", nullptr);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(sw),
        GTK_WIDGET(a->gtext[side]));
    gtk_widget_set_vexpand(sw, true);
    gtk_widget_set_hexpand(sw, true);
    gtk_box_append(GTK_BOX(box), GTK_WIDGET(a->glabel[side]));
    gtk_box_append(GTK_BOX(box), sw);
    return box;
}

/* the side: the table and the genome pane next to each other in a wide
 * window, else one of them, as the toggle says */
static void side_update(App *a)
{   const char *n = adw_toggle_group_get_active_name(
        ADW_TOGGLE_GROUP(a->rswitcher));
    bool genome = n && !strcmp(n, "genome");

    gtk_widget_set_visible(a->rswitcher, !a->wide);
    gtk_widget_set_visible(a->rstack, a->wide || !genome);
    gtk_widget_set_visible(a->genome_page, a->wide || genome);
    gtk_widget_set_hexpand(a->rstack, !a->wide);
    gtk_widget_set_size_request(a->rstack, a->wide ? 560 : -1, -1);
    adw_overlay_split_view_set_max_sidebar_width(
        ADW_OVERLAY_SPLIT_VIEW(a->split), a->wide ? 1600 : 900);
    adw_overlay_split_view_set_sidebar_width_fraction(
        ADW_OVERLAY_SPLIT_VIEW(a->split), a->wide ? 0.5 : 0.4);
}

static void set_wide(App *a, bool wide)
{   a->wide = wide;
    side_update(a);
}

static void on_side_toggle(GObject *o, GParamSpec *ps, void *data)
{   (void)o;
    (void)ps;
    side_update(data);
}

/* a breakpoint applies during the size allocation: change the layout
 * once it is done */
static void wide_later(void *data)
{   App *a = data;

    set_wide(a, a->want_wide);
}

static void on_wide_apply(AdwBreakpoint *bp, void *data)
{   App *a = data;

    (void)bp;
    a->want_wide = true;
    g_idle_add_once(wide_later, a);
}

static void on_wide_unapply(AdwBreakpoint *bp, void *data)
{   App *a = data;

    (void)bp;
    a->want_wide = false;
    g_idle_add_once(wide_later, a);
}

static void build_window(App *a)
{   GtkWidget *tv = adw_toolbar_view_new(), *hb = adw_header_bar_new();
    GtkWidget *split = adw_overlay_split_view_new();
    GtkWidget *left = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    GtkWidget *sw = adw_toggle_group_new();
    GtkWidget *gbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);

    gtk_box_set_homogeneous(GTK_BOX(gbox), true);
    GtkWidget *content = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget *b;
    static const char *modes[] = { "By genotype", "By size",
        "By tasks", "By colony", nullptr };

    a->win = GTK_WINDOW(adw_application_window_new(GTK_APPLICATION(a->app)));
    gtk_window_set_title(a->win, "Tierra");
    gtk_window_set_default_size(a->win, a->shot_w ? a->shot_w : 1280,
        a->shot_h ? a->shot_h : 820);

    /* header bar */
    a->title = ADW_WINDOW_TITLE(adw_window_title_new("Tierra", ""));
    adw_header_bar_set_title_widget(ADW_HEADER_BAR(hb), GTK_WIDGET(a->title));
    b = gtk_button_new_from_icon_name("list-add-symbolic");
    gtk_widget_set_tooltip_text(b, "New run: start a simulator and watch it");
    g_signal_connect(b, "clicked", G_CALLBACK(on_new_run), a);
    adw_header_bar_pack_start(ADW_HEADER_BAR(hb), b);
    b = gtk_button_new_from_icon_name("document-open-symbolic");
    gtk_widget_set_tooltip_text(b, "Open a recording");
    g_signal_connect(b, "clicked", G_CALLBACK(on_open), a);
    adw_header_bar_pack_start(ADW_HEADER_BAR(hb), b);
    b = gtk_button_new_from_icon_name("folder-open-symbolic");
    gtk_widget_set_tooltip_text(b, "Open the genebank directory of a "
        "finished run");
    g_signal_connect(b, "clicked", G_CALLBACK(on_open_folder), a);
    adw_header_bar_pack_start(ADW_HEADER_BAR(hb), b);
    b = gtk_button_new_from_icon_name("network-server-symbolic");
    gtk_widget_set_tooltip_text(b, "Connect to a running simulator");
    g_signal_connect(b, "clicked", G_CALLBACK(on_connect), a);
    adw_header_bar_pack_start(ADW_HEADER_BAR(hb), b);
    a->pause_btn = gtk_button_new_from_icon_name(
        "media-playback-pause-symbolic");
    gtk_widget_set_tooltip_text(a->pause_btn, "Pause or resume the run");
    g_signal_connect(a->pause_btn, "clicked", G_CALLBACK(on_pause), a);
    adw_header_bar_pack_start(ADW_HEADER_BAR(hb), a->pause_btn);
    a->step_btn = gtk_button_new_from_icon_name("media-skip-forward-symbolic");
    gtk_widget_set_tooltip_text(a->step_btn,
        "Run one million instructions, then pause");
    g_signal_connect(a->step_btn, "clicked", G_CALLBACK(on_step), a);
    adw_header_bar_pack_start(ADW_HEADER_BAR(hb), a->step_btn);
    {   static const char *rates[] = { "Soup map 10/s", "Soup map 3/s",
            "Soup map 1/s", nullptr };
        GtkWidget *rd = gtk_drop_down_new_from_strings(rates);

        gtk_drop_down_set_selected(GTK_DROP_DOWN(rd), 1);
        gtk_widget_set_tooltip_text(rd, "How often the soup map is fetched: "
            "the map is the costly part for a live simulator. Statistics "
            "come 10 times a second");
        g_signal_connect(rd, "notify::selected", G_CALLBACK(on_rate), a);
        a->rate_dd = rd;
        adw_header_bar_pack_end(ADW_HEADER_BAR(hb), rd);
    }
    a->mode_dd = gtk_drop_down_new_from_strings(modes);
    gtk_widget_set_tooltip_text(a->mode_dd, "Colour of the soup map");
    g_signal_connect(a->mode_dd, "notify::selected", G_CALLBACK(on_mode), a);
    adw_header_bar_pack_end(ADW_HEADER_BAR(hb), a->mode_dd);
    a->params_btn = gtk_button_new_from_icon_name(
        "preferences-system-symbolic");
    gtk_widget_set_tooltip_text(a->params_btn, "Parameters of the run");
    g_signal_connect(a->params_btn, "clicked", G_CALLBACK(on_params), a);
    adw_header_bar_pack_end(ADW_HEADER_BAR(hb), a->params_btn);
    a->stop_btn = gtk_button_new_from_icon_name(
        "media-playback-stop-symbolic");
    gtk_widget_set_tooltip_text(a->stop_btn,
        "Stop the run: the simulator saves the soup and exits");
    g_signal_connect(a->stop_btn, "clicked", G_CALLBACK(on_stop), a);
    adw_header_bar_pack_end(ADW_HEADER_BAR(hb), a->stop_btn);
    a->save_btn = gtk_button_new_from_icon_name("document-save-symbolic");
    gtk_widget_set_tooltip_text(a->save_btn, "Save the soup now");
    g_signal_connect(a->save_btn, "clicked", G_CALLBACK(on_save), a);
    adw_header_bar_pack_end(ADW_HEADER_BAR(hb), a->save_btn);
    adw_toolbar_view_add_top_bar(ADW_TOOLBAR_VIEW(tv), hb);

    /* left: statistics, soup map, population */
    a->stats = gtk_label_new("");
    gtk_label_set_xalign(GTK_LABEL(a->stats), 0);
    gtk_label_set_wrap(GTK_LABEL(a->stats), true);
    gtk_widget_add_css_class(a->stats, "caption");
    gtk_widget_add_css_class(a->stats, "dim-label");
    a->soup = tg_soup_view_new();
    tg_soup_view_on_pick(TG_SOUP_VIEW(a->soup), on_pick, a);
    tg_soup_view_on_pick_artifact(TG_SOUP_VIEW(a->soup), on_pick_artifact,
        a);
    tg_soup_view_on_view(TG_SOUP_VIEW(a->soup), soup_moved, a);
    a->pop = tg_pop_view_new();
    a->tasks = tg_task_view_new();
    gtk_widget_set_visible(a->tasks, false);
    a->agora1 = tg_agora_view_new();     /* hidden without an agora */
    a->legend = gtk_label_new("");
    gtk_label_set_xalign(GTK_LABEL(a->legend), 0);
    gtk_label_set_wrap(GTK_LABEL(a->legend), true);
    gtk_widget_add_css_class(a->legend, "dim-label");
    gtk_widget_add_css_class(a->legend, "caption");
    a->nosoup = ADW_STATUS_PAGE(adw_status_page_new());
    adw_status_page_set_icon_name(a->nosoup, "view-grid-symbolic");
    adw_status_page_set_title(a->nosoup, "No soup map");
    adw_status_page_set_description(a->nosoup,
        "Open a recording or connect to a simulator.");
    a->soup_stack = gtk_stack_new();
    gtk_stack_add_child(GTK_STACK(a->soup_stack), a->soup);
    gtk_stack_add_child(GTK_STACK(a->soup_stack), GTK_WIDGET(a->nosoup));
    gtk_stack_set_visible_child(GTK_STACK(a->soup_stack),
        GTK_WIDGET(a->nosoup));
    gtk_widget_set_vexpand(a->soup_stack, true);
    {   static const char *caps[9] = { "Instructions", "Cells",
            "Genotypes", "Mean size", "Most common", "World",
            "CPUs per cell", "Colonies", "Trials with a task" };
        /* one row of five tiles (six in a world W run), whatever the
         * width; with ecology E seven to nine, in two rows (tile_show) */
        GtkWidget *tiles = gtk_flow_box_new(),
            *paned, *popbox;

        gtk_flow_box_set_homogeneous(GTK_FLOW_BOX(tiles), true);
        gtk_flow_box_set_selection_mode(GTK_FLOW_BOX(tiles),
            GTK_SELECTION_NONE);
        gtk_flow_box_set_column_spacing(GTK_FLOW_BOX(tiles), 6);
        gtk_flow_box_set_row_spacing(GTK_FLOW_BOX(tiles), 6);
        gtk_flow_box_set_min_children_per_line(GTK_FLOW_BOX(tiles), 5);
        gtk_flow_box_set_max_children_per_line(GTK_FLOW_BOX(tiles), 8);
        a->tiles = tiles;
        for (int i = 0; i < 9; i++)
        {   GtkWidget *t = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0),
                *cap = gtk_label_new(caps[i]);

            gtk_widget_add_css_class(t, "card");
            gtk_widget_add_css_class(cap, "caption");
            gtk_widget_add_css_class(cap, "dim-label");
            gtk_label_set_xalign(GTK_LABEL(cap), 0);
            a->tile_val[i] = gtk_label_new("–");
            gtk_widget_add_css_class(a->tile_val[i], "title-3");
            gtk_widget_add_css_class(a->tile_val[i], "numeric");
            gtk_label_set_xalign(GTK_LABEL(a->tile_val[i]), 0);
            gtk_label_set_ellipsize(GTK_LABEL(a->tile_val[i]),
                PANGO_ELLIPSIZE_END);
            a->tile_sub[i] = gtk_label_new("");
            gtk_widget_add_css_class(a->tile_sub[i], "caption");
            gtk_widget_add_css_class(a->tile_sub[i], "dim-label");
            gtk_label_set_xalign(GTK_LABEL(a->tile_sub[i]), 0);
            gtk_box_append(GTK_BOX(t), cap);
            gtk_box_append(GTK_BOX(t), a->tile_val[i]);
            gtk_label_set_ellipsize(GTK_LABEL(a->tile_sub[i]),
                PANGO_ELLIPSIZE_END);
            if (i >= 1 && i <= 3)
            {   a->spark[i] = tg_spark_new();
                gtk_widget_set_margin_top(a->spark[i], 2);
                gtk_box_append(GTK_BOX(t), a->spark[i]);
            }
            gtk_box_append(GTK_BOX(t), a->tile_sub[i]);
            gtk_widget_set_margin_start(t, 0);
            for (GtkWidget *c = gtk_widget_get_first_child(t); c;
                c = gtk_widget_get_next_sibling(c))
            {   gtk_widget_set_margin_start(c, 10);
                gtk_widget_set_margin_end(c, 10);
            }
            gtk_widget_set_margin_top(gtk_widget_get_first_child(t), 6);
            gtk_widget_set_margin_bottom(gtk_widget_get_last_child(t), 6);
            gtk_label_set_ellipsize(GTK_LABEL(cap), PANGO_ELLIPSIZE_END);
            gtk_flow_box_append(GTK_FLOW_BOX(tiles), t);
            gtk_widget_set_focusable(gtk_widget_get_parent(t), false);
            a->tile[i] = t;
        }
        tile_show(a, 5, false);
        tile_show(a, 6, false);
        tile_show(a, 7, false);
        tile_show(a, 8, false);
        /* the soup map and the heatmap share the height: drag the
         * divider to give either more */
        popbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
        gtk_widget_set_vexpand(a->pop, true);
        gtk_box_append(GTK_BOX(popbox), a->agora1);
        gtk_box_append(GTK_BOX(popbox), a->pop);
        gtk_box_append(GTK_BOX(popbox), a->tasks);
        gtk_box_append(GTK_BOX(popbox), a->legend);
        gtk_widget_set_margin_top(popbox, 4);
        paned = gtk_paned_new(GTK_ORIENTATION_VERTICAL);
        gtk_paned_set_wide_handle(GTK_PANED(paned), true);
        gtk_paned_set_start_child(GTK_PANED(paned), a->soup_stack);
        gtk_paned_set_end_child(GTK_PANED(paned), popbox);
        gtk_paned_set_resize_start_child(GTK_PANED(paned), true);
        gtk_paned_set_shrink_start_child(GTK_PANED(paned), false);
        gtk_paned_set_resize_end_child(GTK_PANED(paned), false);
        gtk_paned_set_shrink_end_child(GTK_PANED(paned), false);
        gtk_widget_set_vexpand(paned, true);
        gtk_box_append(GTK_BOX(left), tiles);
        gtk_box_append(GTK_BOX(left), a->stats);
        gtk_box_append(GTK_BOX(left), paned);
    }
    gtk_widget_set_margin_start(left, 12);
    gtk_widget_set_margin_end(left, 6);
    gtk_widget_set_margin_top(left, 6);
    gtk_widget_set_margin_bottom(left, 6);

    /* right: genotypes and genomes */
    GtkWidget *stack = build_table(a);
    {   AdwToggle *t1 = adw_toggle_new(), *t2 = adw_toggle_new();

        adw_toggle_set_name(t1, "genotypes");
        adw_toggle_set_label(t1, "Genotypes");
        adw_toggle_set_icon_name(t1, "view-list-symbolic");
        adw_toggle_set_name(t2, "genome");
        adw_toggle_set_label(t2, "Genome");
        adw_toggle_set_icon_name(t2, "text-x-generic-symbolic");
        adw_toggle_group_add(ADW_TOGGLE_GROUP(sw), t1);
        adw_toggle_group_add(ADW_TOGGLE_GROUP(sw), t2);
        adw_toggle_group_set_active_name(ADW_TOGGLE_GROUP(sw), "genotypes");
    }
    gtk_box_append(GTK_BOX(gbox), genome_pane(a, 0));
    gtk_box_append(GTK_BOX(gbox), genome_pane(a, 1));
    {   GtkWidget *gv = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
        GtkWidget *key = gtk_label_new(nullptr);

        gtk_label_set_markup(GTK_LABEL(key),
            "<span foreground=\"#3584e4\" weight=\"bold\">templates</span>"
            "  ·  <span foreground=\"#e66100\" weight=\"bold\">their "
            "complement targets</span>  ·  <span background=\"#c01c2840\">"
            "no counterpart in the other genome</span>");
        gtk_label_set_wrap(GTK_LABEL(key), true);
        gtk_label_set_xalign(GTK_LABEL(key), 0);
        gtk_widget_add_css_class(key, "caption");
        gtk_box_append(GTK_BOX(gv), gbox);
        gtk_box_append(GTK_BOX(gv), key);
        gtk_widget_set_vexpand(gbox, true);
        gtk_widget_set_margin_start(gv, 6);
        gtk_widget_set_margin_end(gv, 12);
        gtk_widget_set_margin_top(gv, 6);
        gtk_widget_set_margin_bottom(gv, 6);
        gtk_widget_set_hexpand(gv, true);
        gtk_widget_set_vexpand(gv, true);
        a->genome_page = gv;
    }
    a->rstack = stack;
    a->rswitcher = sw;
    a->split = split;
    {   GtkWidget *right = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6),
            *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);

        gtk_widget_set_halign(sw, GTK_ALIGN_CENTER);
        gtk_widget_set_hexpand(stack, true);
        gtk_widget_set_vexpand(stack, true);
        gtk_widget_set_vexpand(row, true);
        gtk_box_append(GTK_BOX(row), stack);
        gtk_box_append(GTK_BOX(row), a->genome_page);
        g_signal_connect(sw, "notify::active-name",
            G_CALLBACK(on_side_toggle), a);
        gtk_box_append(GTK_BOX(right), sw);
        gtk_box_append(GTK_BOX(right), row);
        gtk_widget_set_margin_top(right, 6);
        /* the table and genomes on the right; in a wide window the genome
         * pane is a column of its own (set_wide) */
        adw_overlay_split_view_set_sidebar(ADW_OVERLAY_SPLIT_VIEW(split),
            right);
    }
    {   GtkWidget *ov = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6),
            *sw2, *bottom, *lv,
            *col = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);

        /* the soups' maps fill the page (open_multi places them) */
        a->soups_grid = gtk_grid_new();
        gtk_grid_set_row_homogeneous(GTK_GRID(a->soups_grid), true);
        gtk_grid_set_column_homogeneous(GTK_GRID(a->soups_grid), true);
        gtk_grid_set_row_spacing(GTK_GRID(a->soups_grid), 10);
        gtk_grid_set_column_spacing(GTK_GRID(a->soups_grid), 10);
        sw2 = a->soups_grid;
        gtk_widget_set_vexpand(sw2, true);
        gtk_widget_set_margin_top(sw2, 6);
        a->lines = tg_lines_view_new();
        a->matrix = tg_matrix_view_new();
        a->agora = tg_agora_view_new();     /* hidden without an agora */
        bottom = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
        lv = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
        {   GtkWidget *cap = gtk_label_new("Cells in every soup over time. "
                "Click a soup map to show that soup.");
            gtk_label_set_xalign(GTK_LABEL(cap), 0);
            gtk_widget_add_css_class(cap, "caption");
            gtk_widget_add_css_class(cap, "dim-label");
            gtk_box_append(GTK_BOX(lv), a->lines);
            gtk_box_append(GTK_BOX(lv), cap);
        }
        gtk_widget_set_hexpand(lv, true);
        gtk_box_append(GTK_BOX(bottom), lv);
        gtk_box_append(GTK_BOX(bottom), a->matrix);
        gtk_box_append(GTK_BOX(ov), sw2);
        gtk_box_append(GTK_BOX(ov), a->agora);
        gtk_box_append(GTK_BOX(ov), bottom);
        gtk_widget_set_margin_start(ov, 12);
        gtk_widget_set_margin_end(ov, 6);
        gtk_widget_set_margin_bottom(ov, 6);

        a->left_stack = adw_view_stack_new();
        adw_view_stack_add_titled_with_icon(ADW_VIEW_STACK(a->left_stack),
            left, "soup", "Soup", "view-grid-symbolic");
        adw_view_stack_add_titled_with_icon(ADW_VIEW_STACK(a->left_stack),
            ov, "soups", "All soups", "view-app-grid-symbolic");
        a->left_switcher = adw_inline_view_switcher_new();
        adw_inline_view_switcher_set_stack(
            ADW_INLINE_VIEW_SWITCHER(a->left_switcher),
            ADW_VIEW_STACK(a->left_stack));
        gtk_widget_set_halign(a->left_switcher, GTK_ALIGN_CENTER);
        gtk_widget_set_margin_top(a->left_switcher, 6);
        gtk_widget_set_visible(a->left_switcher, false);
        gtk_widget_set_vexpand(a->left_stack, true);
        gtk_box_append(GTK_BOX(col), a->left_switcher);
        gtk_box_append(GTK_BOX(col), a->left_stack);
        adw_overlay_split_view_set_content(ADW_OVERLAY_SPLIT_VIEW(split), col);
    }
    adw_overlay_split_view_set_sidebar_position(ADW_OVERLAY_SPLIT_VIEW(split),
        GTK_PACK_END);
    adw_overlay_split_view_set_min_sidebar_width(
        ADW_OVERLAY_SPLIT_VIEW(split), 360);
    adw_overlay_split_view_set_max_sidebar_width(
        ADW_OVERLAY_SPLIT_VIEW(split), 900);
    adw_overlay_split_view_set_sidebar_width_fraction(
        ADW_OVERLAY_SPLIT_VIEW(split), 0.4);
    gtk_widget_set_vexpand(split, true);

    /* bottom: the timeline of a recording */
    a->replay_bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    a->play_btn = gtk_button_new_from_icon_name(
        "media-playback-start-symbolic");
    gtk_widget_set_tooltip_text(a->play_btn, "Play the recording");
    g_signal_connect(a->play_btn, "clicked", G_CALLBACK(on_play), a);
    a->scale = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 1, 1);
    gtk_scale_set_draw_value(GTK_SCALE(a->scale), false);
    gtk_widget_set_hexpand(a->scale, true);
    g_signal_connect(a->scale, "value-changed", G_CALLBACK(on_scale), a);
    gtk_box_append(GTK_BOX(a->replay_bar), a->play_btn);
    gtk_box_append(GTK_BOX(a->replay_bar), a->scale);
    gtk_widget_set_margin_start(a->replay_bar, 12);
    gtk_widget_set_margin_end(a->replay_bar, 12);
    gtk_widget_set_margin_bottom(a->replay_bar, 6);
    gtk_widget_set_visible(a->replay_bar, false);

    gtk_box_append(GTK_BOX(content), split);
    gtk_box_append(GTK_BOX(content), a->replay_bar);
    a->toasts = ADW_TOAST_OVERLAY(adw_toast_overlay_new());
    adw_toast_overlay_set_child(a->toasts, content);
    adw_toolbar_view_set_content(ADW_TOOLBAR_VIEW(tv),
        GTK_WIDGET(a->toasts));
    adw_application_window_set_content(ADW_APPLICATION_WINDOW(a->win), tv);
    g_signal_connect(a->win, "close-request", G_CALLBACK(on_close_request), a);
    /* a wide window (a 21:9 screen): table and genomes side by side */
    gtk_widget_set_size_request(GTK_WIDGET(a->win), 800, 560);
    {   AdwBreakpoint *bp = adw_breakpoint_new(
            adw_breakpoint_condition_parse("min-width: 1800px"));

        g_signal_connect(bp, "apply", G_CALLBACK(on_wide_apply), a);
        g_signal_connect(bp, "unapply", G_CALLBACK(on_wide_unapply), a);
        adw_application_window_add_breakpoint(
            ADW_APPLICATION_WINDOW(a->win), bp);
    }
    if (a->select_arg && strlen(a->select_arg) >= 5)
    {   /* --select SIZELABEL also opens the genome view */
        adw_toggle_group_set_active_name(ADW_TOGGLE_GROUP(sw), "genome");
    }
    side_update(a);
}

static void on_activate(GApplication *app, void *data)
{   App *a = data;

    (void)app;
    if (a->win)
    {   gtk_window_present(a->win);
        return;
    }
    a->model = tg_model_new(on_live, a);
    a->single_model = a->model;
    a->map_every = 3;
    tg_model_set_map_every(a->model, a->map_every);
    build_window(a);
    gtk_window_present(a->win);
    stats_update(a);
    if (a->open_path)
        open_file(a, a->open_path);
    else if (a->connect)
        connect_to(a, a->connect_path);
    else if (a->new_case)
    {   uint32_t seed = a->new_seed ? a->new_seed :
            (uint32_t)g_random_int_range(1, 2147483647);
        bool net = !strcmp(a->new_case, "net");

        if (a->new_soups > 1 || net)
            start_multi(a, a->new_case, net, a->new_soups > 1 ?
                a->new_soups : 2, seed, net ? 0 : 50, true);
        else
            start_run(a, a->new_case, seed);
    }
    else if (a->multi_arg)
        open_multi(a, a->multi_arg);
    if (a->select_arg && strlen(a->select_arg) >= 5)
    {   TgKey k = { 0 };

        k.size = (uint32_t)atoi(a->select_arg);
        g_strlcpy(k.label, a->select_arg + strlen(a->select_arg) - 3, 4);
        on_pick(&k, a);
    }
    if (a->color_arg)
        gtk_drop_down_set_selected(GTK_DROP_DOWN(a->mode_dd),
            !strcmp(a->color_arg, "colony") ? 3 :
            !strcmp(a->color_arg, "tasks") ? 2 :
            !strcmp(a->color_arg, "size") ? 1 : 0);
    if (a->zoom > 1)
        tg_soup_view_set_zoom(TG_SOUP_VIEW(a->soup), a->zoom, a->zoom_x,
            a->zoom_y);
    if (a->show_params)
        g_timeout_add(2500, open_params_later, a);
    if (a->shot_path)
        a->shot_timer = g_timeout_add(a->connect || a->new_case ||
            a->multi_arg ? 4000 : 1500, shot_freeze, a);
}

int main(int argc, char **argv)
{   App a = { 0 };
    int i, rc;

    for (i = 1; i < argc; i++)
        if (!strcmp(argv[i], "--connect"))
        {   a.connect = true;
            if (i + 1 < argc && argv[i + 1][0] != '-')
                a.connect_path = argv[++i];
        }
        else if (!strcmp(argv[i], "--screenshot") && i + 1 < argc)
            a.shot_path = argv[++i];
        else if (!strcmp(argv[i], "--size") && i + 1 < argc)
        {   if (sscanf(argv[++i], "%dx%d", &a.shot_w, &a.shot_h) != 2)
                a.shot_w = a.shot_h = 0;
        }
        else if (!strcmp(argv[i], "--select") && i + 1 < argc)
            a.select_arg = argv[++i];
        else if (!strcmp(argv[i], "--color") && i + 1 < argc)
            a.color_arg = argv[++i];
        else if (!strcmp(argv[i], "--zoom") && i + 1 < argc)
        {   a.zoom_x = a.zoom_y = 0.5f;
            if (sscanf(argv[++i], "%f,%f,%f", &a.zoom, &a.zoom_x,
                &a.zoom_y) < 1)
                a.zoom = 1;
        }
        else if (!strcmp(argv[i], "--new") && i + 1 < argc)
            a.new_case = argv[++i];
        else if (!strcmp(argv[i], "--show-params"))
            a.show_params = true;
        else if (!strcmp(argv[i], "--multi") && i + 1 < argc)
            a.multi_arg = argv[++i];
        else if (!strcmp(argv[i], "--soups") && i + 1 < argc)
            a.new_soups = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--seed") && i + 1 < argc)
            a.new_seed = (uint32_t)strtoul(argv[++i], nullptr, 10);
        else if (argv[i][0] != '-' && !a.open_path)
            a.open_path = argv[i];     /* a recording or a genebank */
        else
        {   fprintf(stderr, "usage: tierra-gui [RECORDING | GENEBANK-DIR | "
                "--connect [SOCKET] | --new CASE [--seed N]] [--select "
                "SIZELABEL] [--color tasks|colony|size] [--zoom Z[,FX,FY]] "
                "[--screenshot FILE [--size WxH]]\n");
            return 2;
        }
    a.app = adw_application_new("org.tierra.Observer",
        G_APPLICATION_NON_UNIQUE);
    g_signal_connect(a.app, "activate", G_CALLBACK(on_activate), &a);
    rc = g_application_run(G_APPLICATION(a.app), 1, argv);
    if (a.soups)
        g_ptr_array_unref(a.soups);
    if (a.single_model)
        tg_model_free(a.single_model);
    g_object_unref(a.app);
    return rc;
}
