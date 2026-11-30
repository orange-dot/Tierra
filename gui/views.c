/* views.c - soup map and population views of tierra-gui (Phase 5)
 *
 * Both draw a pixel buffer uploaded as a GdkTexture and scale it without
 * smoothing, so one slot or one size class stays one sharp block.
 *
 * Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
 * all of it, under the terms of the Tierra license in tierra/license.h.
 */

#include "views.h"
#include <adwaita.h>
#include <math.h>

/* ---- colours ---- */

static void hsv(float h, float s, float v, float rgb[3])
{   float r, g, b;

    gtk_hsv_to_rgb(h - floorf(h), s, v, &r, &g, &b);
    rgb[0] = r;
    rgb[1] = g;
    rgb[2] = b;
}

void tg_genotype_color(uint32_t size, const char *label, TgColorMode mode,
    uint32_t minsize, uint32_t maxsize, float rgb[3])
{   if (mode == TG_COLOR_SIZE)
    {   float t = maxsize > minsize ?
            (float)(size - minsize) / (float)(maxsize - minsize) : 0.5f;
        hsv(0.72f * (1.0f - t), 0.70f, 0.90f, rgb);
    }
    else
    {   uint32_t h = 2166136261u;
        int i;

        h = (h ^ size) * 16777619u;
        for (i = 0; i < 3 && label[i]; i++)
            h = (h ^ (uint8_t)label[i]) * 16777619u;
        hsv((float)(h % 1000) / 1000.0f, 0.55f + (float)(h >> 20 & 7) / 30.0f,
            0.80f + (float)(h >> 24 & 7) / 40.0f, rgb);
    }
}

static bool dark_style(void)
{   return adw_style_manager_get_dark(adw_style_manager_get_default());
}

static GdkTexture *texture_rgba(const uint8_t *px, int w, int h)
{   GBytes *b = g_bytes_new(px, (size_t)w * (size_t)h * 4);
    GdkTexture *t = gdk_memory_texture_new(w, h, GDK_MEMORY_R8G8B8A8, b,
        (size_t)w * 4);

    g_bytes_unref(b);
    return t;
}

/* the largest rectangle of aspect w:h centred in the widget */
static graphene_rect_t fit(GtkWidget *wd, int w, int h)
{   float W = (float)gtk_widget_get_width(wd),
        H = (float)gtk_widget_get_height(wd), s;

    s = fminf(W / (float)w, H / (float)h);
    return GRAPHENE_RECT_INIT((W - s * (float)w) / 2, (H - s * (float)h) / 2,
        s * (float)w, s * (float)h);
}

/* ---- soup map ---- */

struct _TgSoupView
{   GtkWidget parent;
    GdkTexture *tex;
    int gw, gh;                  /* grid columns and rows */
    TgSoupMap map;               /* a copy, for hover and pick */
    TgCell *cells;
    uint32_t ncells;
    void (*pick)(const TgKey *key, void *data);
    void *pick_data;
};

G_DEFINE_FINAL_TYPE(TgSoupView, tg_soup_view, GTK_TYPE_WIDGET)

static void soup_clear(TgSoupView *v)
{   g_clear_pointer(&v->map.dict, g_free);
    g_clear_pointer(&v->map.slots, g_free);
    g_clear_pointer(&v->cells, g_free);
    v->map.nslots = v->map.ngeno = v->ncells = 0;
}

static void soup_snapshot(GtkWidget *w, GtkSnapshot *s)
{   TgSoupView *v = TG_SOUP_VIEW(w);

    if (v->tex)
    {   graphene_rect_t r = fit(w, v->gw, v->gh);
        gtk_snapshot_append_scaled_texture(s, v->tex,
            GSK_SCALING_FILTER_NEAREST, &r);
    }
}

/* the slot under widget point x, y; -1 outside the grid */
static int64_t soup_slot(TgSoupView *v, double x, double y)
{   graphene_rect_t r;
    int64_t cx, cy, slot;

    if (!v->map.nslots)
        return -1;
    r = fit(GTK_WIDGET(v), v->gw, v->gh);
    if (x < r.origin.x || y < r.origin.y || x >= r.origin.x + r.size.width ||
        y >= r.origin.y + r.size.height)
        return -1;
    cx = (int64_t)((x - r.origin.x) / r.size.width * v->gw);
    cy = (int64_t)((y - r.origin.y) / r.size.height * v->gh);
    slot = cy * v->gw + cx;
    return slot < v->map.nslots ? slot : -1;
}

static gboolean soup_tooltip(GtkWidget *w, int x, int y, gboolean kb,
    GtkTooltip *tip, void *data)
{   TgSoupView *v = TG_SOUP_VIEW(w);
    int64_t slot = soup_slot(v, x, y);
    uint32_t e, i;
    char *text;

    (void)kb;
    (void)data;
    if (slot < 0)
        return false;
    e = v->map.slots[slot];
    if (!e)
        text = g_strdup_printf("slot %" G_GINT64_FORMAT ": free", slot);
    else
    {   const TgKey *k = &v->map.dict[(e & ~0x80000000u) - 1];
        const TgCell *c = nullptr;

        for (i = 0; i < v->ncells && !c; i++)
        {   const TgCell *x2 = &v->cells[i];
            if ((uint64_t)slot >= x2->addr &&
                (uint64_t)slot < (uint64_t)x2->addr + x2->size)
                c = x2;
            else if (x2->dsize && (uint64_t)slot >= x2->daddr &&
                (uint64_t)slot < (uint64_t)x2->daddr + x2->dsize)
                c = x2;
        }
        if (c)
            text = g_strdup_printf("slot %" G_GINT64_FORMAT ": %04u%s%s\n"
                "cell at %u, size %u, %u CPU%s, %u instructions executed,"
                " %u daughters", slot, k->size, k->label,
                (e & 0x80000000u) ? " (daughter memory)" : "", c->addr,
                c->size, c->ncpu, c->ncpu == 1 ? "" : "s", c->inst,
                c->fecundity);
        else
            text = g_strdup_printf("slot %" G_GINT64_FORMAT ": %04u%s%s",
                slot, k->size, k->label,
                (e & 0x80000000u) ? " (daughter memory)" : "");
    }
    gtk_tooltip_set_text(tip, text);
    g_free(text);
    return true;
}

static void soup_click(GtkGestureClick *g, int n, double x, double y,
    void *data)
{   TgSoupView *v = data;
    int64_t slot = soup_slot(v, x, y);
    uint32_t e;

    (void)g;
    (void)n;
    if (slot < 0 || !v->pick || !(e = v->map.slots[slot]))
        return;
    v->pick(&v->map.dict[(e & ~0x80000000u) - 1], v->pick_data);
}

static void soup_dispose(GObject *o)
{   TgSoupView *v = TG_SOUP_VIEW(o);

    g_clear_object(&v->tex);
    soup_clear(v);
    G_OBJECT_CLASS(tg_soup_view_parent_class)->dispose(o);
}

static void tg_soup_view_class_init(TgSoupViewClass *c)
{   G_OBJECT_CLASS(c)->dispose = soup_dispose;
    GTK_WIDGET_CLASS(c)->snapshot = soup_snapshot;
}

static void tg_soup_view_init(TgSoupView *v)
{   GtkGesture *g = gtk_gesture_click_new();

    gtk_widget_set_has_tooltip(GTK_WIDGET(v), true);
    g_signal_connect(v, "query-tooltip", G_CALLBACK(soup_tooltip), nullptr);
    g_signal_connect(g, "released", G_CALLBACK(soup_click), v);
    gtk_widget_add_controller(GTK_WIDGET(v), GTK_EVENT_CONTROLLER(g));
    gtk_widget_set_hexpand(GTK_WIDGET(v), true);
    gtk_widget_set_vexpand(GTK_WIDGET(v), true);
    gtk_widget_set_size_request(GTK_WIDGET(v), 300, 200);
}

GtkWidget *tg_soup_view_new(void)
{   return g_object_new(TG_TYPE_SOUP_VIEW, nullptr);
}

void tg_soup_view_on_pick(TgSoupView *v,
    void (*pick)(const TgKey *key, void *data), void *data)
{   v->pick = pick;
    v->pick_data = data;
}

void tg_soup_view_set(TgSoupView *v, const TgView *view, TgColorMode mode,
    const TgKey *sel)
{   const TgSoupMap *m = view->map;
    uint32_t i, minsz = UINT32_MAX, maxsz = 0;
    uint8_t *px, free_c[3], (*gc)[3] = nullptr;
    bool dark = dark_style();

    soup_clear(v);
    g_clear_object(&v->tex);
    if (!m || !m->nslots)
    {   gtk_widget_queue_draw(GTK_WIDGET(v));
        return;
    }
    v->map.nslots = m->nslots;
    v->map.ngeno = m->ngeno;
    v->map.slots = g_memdup2(m->slots, m->nslots * sizeof *m->slots);
    v->map.dict = g_memdup2(m->dict, (m->ngeno ? m->ngeno : 1) *
        sizeof *m->dict);
    v->ncells = view->ncells;
    v->cells = view->ncells ? g_memdup2(view->cells,
        view->ncells * sizeof *view->cells) : nullptr;
    v->gw = (int)ceil(sqrt((double)m->nslots * 1.5));
    v->gh = (int)((m->nslots + (uint32_t)v->gw - 1) / (uint32_t)v->gw);

    for (i = 0; i < m->ngeno; i++)
    {   if (m->dict[i].size < minsz)
            minsz = m->dict[i].size;
        if (m->dict[i].size > maxsz)
            maxsz = m->dict[i].size;
    }
    gc = g_malloc_n(m->ngeno ? m->ngeno : 1, sizeof *gc);
    for (i = 0; i < m->ngeno; i++)
    {   float rgb[3], k = 1.0f;
        int j;

        tg_genotype_color(m->dict[i].size, m->dict[i].label, mode, minsz,
            maxsz, rgb);
        if (sel && sel->size && (sel->size != m->dict[i].size ||
            memcmp(sel->label, m->dict[i].label, 3)))
            k = dark ? 0.28f : 0.35f;        /* dim what is not selected */
        for (j = 0; j < 3; j++)
            gc[i][j] = (uint8_t)lrintf(255.0f * (sel && sel->size && k < 1 ?
                (dark ? rgb[j] * k : 1.0f - (1.0f - rgb[j]) * k) : rgb[j]));
    }
    free_c[0] = free_c[1] = free_c[2] = dark ? 38 : 232;
    px = g_malloc0((size_t)v->gw * (size_t)v->gh * 4);
    for (i = 0; i < m->nslots; i++)
    {   uint32_t e = m->slots[i], gi = (e & ~0x80000000u);
        uint8_t *p = px + 4 * (size_t)i;
        const uint8_t *c = free_c;
        float k = 1.0f;

        if (gi && gi <= m->ngeno)
        {   c = gc[gi - 1];
            if (e & 0x80000000u)
                k = 0.62f;                     /* daughter memory */
        }
        p[0] = (uint8_t)(c[0] * k);
        p[1] = (uint8_t)(c[1] * k);
        p[2] = (uint8_t)(c[2] * k);
        p[3] = 255;
    }
    v->tex = texture_rgba(px, v->gw, v->gh);
    g_free(px);
    g_free(gc);
    gtk_widget_queue_draw(GTK_WIDGET(v));
}

/* ---- population over time ---- */

struct _TgPopView
{   GtkWidget parent;
    GdkTexture *tex;
    int tw, th;                  /* samples, sizes */
    uint32_t maxsize;
    double now_x;                /* 0..1, the current instant; < 0 none */
};

G_DEFINE_FINAL_TYPE(TgPopView, tg_pop_view, GTK_TYPE_WIDGET)

#define POP_LEFT 34.0f           /* room for the size labels */

static void pop_snapshot(GtkWidget *w, GtkSnapshot *s)
{   TgPopView *v = TG_POP_VIEW(w);
    float W = (float)gtk_widget_get_width(w),
        H = (float)gtk_widget_get_height(w);
    graphene_rect_t r = GRAPHENE_RECT_INIT(POP_LEFT, 4, W - POP_LEFT - 4,
        H - 8);
    GdkRGBA fg, line = { 1, 1, 1, 0.25f };
    uint32_t step, sz;

    if (!v->tex || r.size.width < 10 || r.size.height < 10)
        return;
    gtk_widget_get_color(w, &fg);
    gtk_snapshot_append_scaled_texture(s, v->tex, GSK_SCALING_FILTER_NEAREST,
        &r);
    /* size ticks: a line and a label every 20 (every 50 above 200) */
    step = v->maxsize > 200 ? 50 : 20;
    for (sz = step; sz < v->maxsize; sz += step)
    {   float y = r.origin.y + r.size.height *
            (1.0f - ((float)sz + 0.5f) / (float)v->maxsize);
        PangoLayout *l = gtk_widget_create_pango_layout(w, nullptr);
        char t[16];

        gtk_snapshot_append_color(s, &line,
            &GRAPHENE_RECT_INIT(r.origin.x, y, r.size.width, 1));
        g_snprintf(t, sizeof t, "%u", sz);
        pango_layout_set_text(l, t, -1);
        gtk_snapshot_save(s);
        gtk_snapshot_translate(s, &GRAPHENE_POINT_INIT(2, y - 8));
        gtk_snapshot_append_layout(s, l, &fg);
        gtk_snapshot_restore(s);
        g_object_unref(l);
    }
    if (v->now_x >= 0)
    {   GdkRGBA mark = { 1, 0.3f, 0.2f, 0.9f };
        gtk_snapshot_append_color(s, &mark, &GRAPHENE_RECT_INIT(
            r.origin.x + (float)v->now_x * r.size.width - 1, r.origin.y, 2,
            r.size.height));
    }
}

static void pop_dispose(GObject *o)
{   g_clear_object(&TG_POP_VIEW(o)->tex);
    G_OBJECT_CLASS(tg_pop_view_parent_class)->dispose(o);
}

static void tg_pop_view_class_init(TgPopViewClass *c)
{   G_OBJECT_CLASS(c)->dispose = pop_dispose;
    GTK_WIDGET_CLASS(c)->snapshot = pop_snapshot;
}

static void tg_pop_view_init(TgPopView *v)
{   v->now_x = -1;
    gtk_widget_set_hexpand(GTK_WIDGET(v), true);
    gtk_widget_set_size_request(GTK_WIDGET(v), 300, 180);
    gtk_widget_set_tooltip_text(GTK_WIDGET(v),
        "Population by genome size over time (log scale)");
}

GtkWidget *tg_pop_view_new(void)
{   return g_object_new(TG_TYPE_POP_VIEW, nullptr);
}

/* a dark-to-bright ramp for the heatmap */
static void ramp(float t, uint8_t out[3])
{   static const float stops[5][3] = {
        { 0.07f, 0.04f, 0.20f }, { 0.30f, 0.10f, 0.50f },
        { 0.75f, 0.20f, 0.40f }, { 0.98f, 0.55f, 0.15f },
        { 0.99f, 0.95f, 0.55f } };
    float x = fminf(fmaxf(t, 0), 1) * 4;
    int i = (int)fminf(x, 3), j;

    for (j = 0; j < 3; j++)
        out[j] = (uint8_t)lrintf(255.0f * (stops[i][j] + (x - (float)i) *
            (stops[i + 1][j] - stops[i][j])));
}

void tg_pop_view_set(TgPopView *v, const TgModel *m, uint64_t now)
{   uint32_t n = tg_model_npop(m), i, sz, maxpop = 1, maxsize = 0;
    uint8_t *px;
    int x;

    g_clear_object(&v->tex);
    v->now_x = -1;
    if (!n)
    {   gtk_widget_queue_draw(GTK_WIDGET(v));
        return;
    }
    for (i = 0; i < n; i++)
    {   const TgPopSample *p = tg_model_pop(m, i);
        for (sz = 0; sz < p->nsize; sz++)
            if (p->pop[sz])
            {   if (sz + 1 > maxsize)
                    maxsize = sz + 1;
                if (p->pop[sz] > maxpop)
                    maxpop = p->pop[sz];
            }
    }
    if (!maxsize)
        maxsize = 1;
    maxsize += maxsize / 10 + 1;             /* headroom above the largest */
    v->maxsize = maxsize;
    /* at most 1000 columns: several samples share one */
    v->tw = (int)(n < 1000 ? n : 1000);
    v->th = (int)maxsize;
    px = g_malloc0((size_t)v->tw * (size_t)v->th * 4);
    for (x = 0; x < v->tw; x++)
    {   uint32_t a = (uint32_t)((uint64_t)x * n / (uint32_t)v->tw),
            b = (uint32_t)((uint64_t)(x + 1) * n / (uint32_t)v->tw);

        if (b <= a)
            b = a + 1;
        for (sz = 0; sz < maxsize; sz++)
        {   uint64_t sum = 0;
            uint8_t *p = px + 4 * ((size_t)(maxsize - 1 - sz) *
                (size_t)v->tw + (size_t)x);

            for (i = a; i < b; i++)
            {   const TgPopSample *s = tg_model_pop(m, i);
                if (sz < s->nsize)
                    sum += s->pop[sz];
            }
            sum /= (b - a);
            ramp(sum ? (float)(log1p((double)sum) / log1p((double)maxpop))
                * 0.92f + 0.08f : 0.0f, p);
            p[3] = 255;
        }
        if (now && tg_model_pop(m, a)->inst <= now &&
            (b >= n || tg_model_pop(m, b)->inst > now))
            v->now_x = ((double)x + 0.5) / v->tw;
    }
    v->tex = texture_rgba(px, v->tw, v->th);
    g_free(px);
    gtk_widget_queue_draw(GTK_WIDGET(v));
}
