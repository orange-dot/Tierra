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

void tg_task_color(uint32_t mask, bool dark, float rgb[3])
{   int t, top = -1, n = 0;

    for (t = 0; t < TG_NTASK; t++)
        if (mask & (1u << t))
        {   top = t;
            n++;
        }
    if (top < 0)
    {   rgb[0] = rgb[1] = rgb[2] = dark ? 0.36f : 0.62f;
        return;
    }
    /* NOT red ... EQU violet */
    hsv(0.80f * (float)top / (float)(TG_NTASK - 1), 0.78f,
        0.60f + 0.40f * (float)n / (float)TG_NTASK, rgb);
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
    float aspect;                /* the shape the grid was laid out for */
    uint8_t *slotpx;             /* the colour of each slot, RGB */
    TgSoupMap map;               /* a copy, for hover and pick */
    TgCell *cells;
    uint32_t ncells;
    TgECell *ecells;             /* world W: a copy of the EMAP cells */
    uint32_t necells, rewarded;
    uint32_t *ips, nips;         /* and their instruction pointers */
    GHashTable *colsize;         /* colony serial -> live cells in it */
    TgArtifact *arts;            /* ecology E: a copy of the EMAP artifacts */
    uint32_t narts;
    uint64_t work;               /* the work units of that EMAP */
    uint32_t minsz, maxsz;       /* the genotype sizes of the soup map */
    uint32_t hovered;            /* serial of the colony under the pointer */
    TgColorMode mode;
    bool world;
    float zoom, ox, oy;          /* shown: from ox, oy (fractions), 1/zoom */
    double px, py;               /* the pointer, for zooming about it */
    float ox0, oy0;              /* at the start of a drag */
    bool dragged;
    bool arcs;                   /* transfers were drawn last frame */
    TgSoupCode code;             /* a copy of the view's stretch, if any */
    const TgModel *model;
    const TgModel *ram;          /* RAM's place (step A7): the model's */
    void (*moved)(void *data);
    void *moved_data;
    void (*pick)(const TgKey *key, void *data);
    void *pick_data;
    void (*pick_art)(uint32_t slot, void *data);
    void *pick_art_data;
};

G_DEFINE_FINAL_TYPE(TgSoupView, tg_soup_view, GTK_TYPE_WIDGET)

static void soup_clear(TgSoupView *v)
{   g_clear_pointer(&v->map.dict, g_free);
    g_clear_pointer(&v->map.slots, g_free);
    g_clear_pointer(&v->cells, g_free);
    g_clear_pointer(&v->ecells, g_free);
    g_clear_pointer(&v->ips, g_free);
    v->nips = 0;
    g_clear_pointer(&v->colsize, g_hash_table_unref);
    g_clear_pointer(&v->arts, g_free);
    v->narts = 0;
    g_clear_pointer(&v->code.ops, g_free);
    v->code.n = 0;
    g_clear_pointer(&v->slotpx, g_free);
    v->map.nslots = v->map.ngeno = v->ncells = v->necells = 0;
    v->world = false;
}

/* the whole grid as drawn: the fitted rectangle scaled by the zoom and
 * moved by the offset; *clip is the fitted rectangle */
static graphene_rect_t soup_rect(TgSoupView *v, graphene_rect_t *clip)
{   graphene_rect_t r = fit(GTK_WIDGET(v), v->gw, v->gh), R;

    R.size.width = r.size.width * v->zoom;
    R.size.height = r.size.height * v->zoom;
    R.origin.x = r.origin.x - v->ox * R.size.width;
    R.origin.y = r.origin.y - v->oy * R.size.height;
    if (clip)
        *clip = r;
    return R;
}

static void soup_clamp(TgSoupView *v)
{   float lim;

    if (v->zoom < 1.0f)
        v->zoom = 1.0f;
    lim = 1.0f - 1.0f / v->zoom;
    v->ox = fminf(fmaxf(v->ox, 0.0f), lim);
    v->oy = fminf(fmaxf(v->oy, 0.0f), lim);
}

/* the largest zoom: a slot 32 pixels wide */
static float soup_maxzoom(TgSoupView *v)
{   graphene_rect_t r = fit(GTK_WIDGET(v), v->gw ? v->gw : 1,
        v->gh ? v->gh : 1);

    return r.size.width > 0 ? fmaxf(1.0f, 32.0f * (float)v->gw /
        r.size.width) : 1.0f;
}

static float widget_aspect(GtkWidget *w)
{   float W = (float)gtk_widget_get_width(w),
        H = (float)gtk_widget_get_height(w);

    return W > 0 && H > 0 ? fminf(fmaxf(W / H, 0.25f), 8.0f) : 1.5f;
}

/* lay the slots out in a grid of the given shape: the soup fills its
 * space on any screen */
static void soup_build(TgSoupView *v, float aspect)
{   uint32_t i, n = v->map.nslots;
    uint8_t *px;

    g_clear_object(&v->tex);
    v->aspect = aspect;
    if (!n || !v->slotpx)
        return;
    v->gw = (int)ceil(sqrt((double)n * aspect));
    if (v->gw < 1)
        v->gw = 1;
    v->gh = (int)((n + (uint32_t)v->gw - 1) / (uint32_t)v->gw);
    px = g_malloc0((size_t)v->gw * (size_t)v->gh * 4);
    for (i = 0; i < n; i++)
    {   memcpy(px + 4 * (size_t)i, v->slotpx + 3 * (size_t)i, 3);
        px[4 * (size_t)i + 3] = 255;
    }
    v->tex = texture_rgba(px, v->gw, v->gh);
    g_free(px);
}

void tg_opcode_color(uint8_t op, float rgb[3])
{   if (op == 0)
        rgb[0] = rgb[1] = rgb[2] = 0.08f;
    else if (op == 1)
        rgb[0] = rgb[1] = rgb[2] = 0.96f;
    else
        hsv(0.618034f * (float)op, 0.80f, 0.92f, rgb);
}

/* the width of a slot on screen */
static float soup_slotpx(TgSoupView *v)
{   graphene_rect_t R = soup_rect(v, nullptr);

    return v->gw ? R.size.width / (float)v->gw : 0;
}

bool tg_soup_view_window(TgSoupView *v, uint32_t *addr, uint32_t *n)
{   graphene_rect_t r, R;
    int64_t y0, y1;

    if (!v->tex || !v->map.nslots || soup_slotpx(v) < 8)
        return false;
    R = soup_rect(v, &r);
    y0 = (int64_t)((r.origin.y - R.origin.y) / R.size.height * v->gh);
    y1 = (int64_t)((r.origin.y + r.size.height - R.origin.y) /
        R.size.height * v->gh) + 1;
    y0 = y0 < 0 ? 0 : y0;
    y1 = y1 > v->gh ? v->gh : y1;
    *addr = (uint32_t)(y0 * v->gw);
    *n = (uint32_t)((y1 - y0) * v->gw);
    if (*addr + *n > v->map.nslots)
        *n = v->map.nslots - *addr;
    return *n > 0;
}

/* at a slot of 8 px or more: each instruction of the stretch in view as
 * a square of its opcode's colour inside the slot */
static void soup_code(TgSoupView *v, GtkSnapshot *s, graphene_rect_t clip,
    graphene_rect_t R)
{   float sw = R.size.width / (float)v->gw, sh = R.size.height /
        (float)v->gh, in = sw * 0.22f;
    uint32_t k;

    for (k = 0; k < v->code.n; k++)
    {   uint32_t a = (v->code.addr + k) % v->map.nslots;
        float x = R.origin.x + sw * (float)(a % (uint32_t)v->gw),
            y = R.origin.y + sh * (float)(a / (uint32_t)v->gw), rgb[3];
        GdkRGBA c;

        if (!v->map.slots[a] || x + sw < clip.origin.x ||
            y + sh < clip.origin.y || x > clip.origin.x + clip.size.width ||
            y > clip.origin.y + clip.size.height)
            continue;
        tg_opcode_color(v->code.ops[k], rgb);
        c = (GdkRGBA){ rgb[0], rgb[1], rgb[2], 1 };
        gtk_snapshot_append_color(s, &c, &GRAPHENE_RECT_INIT(x + in,
            y + in, sw - 2 * in, sh - 2 * in));
    }
}

/* at a slot of 4 px or more: each CPU's instruction pointer as a dot
 * with a dark rim, so that it shows on any colour */
static void soup_ips(TgSoupView *v, GtkSnapshot *s, graphene_rect_t clip,
    graphene_rect_t R)
{   float sw = R.size.width / (float)v->gw, sh = R.size.height /
        (float)v->gh, d = fmaxf(3.0f, sw * 0.5f);
    GdkRGBA rim = { 0, 0, 0, 0.85f }, dot = { 1, 1, 1, 1 };
    uint32_t k;

    for (k = 0; k < v->nips; k++)
    {   uint32_t a = v->ips[k] % v->map.nslots;
        float x = R.origin.x + sw * ((float)(a % (uint32_t)v->gw) + 0.5f),
            y = R.origin.y + sh * ((float)(a / (uint32_t)v->gw) + 0.5f);

        if (x < clip.origin.x || y < clip.origin.y ||
            x > clip.origin.x + clip.size.width ||
            y > clip.origin.y + clip.size.height)
            continue;
        gtk_snapshot_append_color(s, &rim, &GRAPHENE_RECT_INIT(x - d / 2 - 1,
            y - d / 2 - 1, d + 2, d + 2));
        gtk_snapshot_append_color(s, &dot, &GRAPHENE_RECT_INIT(x - d / 2,
            y - d / 2, d, d));
    }
}

/* ecology E: the live cells of the colony of cell c (1 for none) */
static uint32_t colony_size(const TgSoupView *v, const TgECell *c)
{   return c->colony && v->colsize ? GPOINTER_TO_UINT(g_hash_table_lookup(
        v->colsize, GUINT_TO_POINTER(c->colony))) : 1;
}

/* the colour of colony serial n: hues spread by the golden ratio */
static void colony_color(uint32_t n, bool dark, float rgb[3])
{   float h = fmodf((float)n * 0.618034f, 1.0f) * 6.0f, f = h - floorf(h);
    float s = 0.65f, val = dark ? 0.85f : 0.80f;
    float p = val * (1 - s), q = val * (1 - s * f), t = val * (1 - s * (1 -
        f));

    switch ((int)h % 6)
    {   case 0: rgb[0] = val; rgb[1] = t; rgb[2] = p; break;
        case 1: rgb[0] = q; rgb[1] = val; rgb[2] = p; break;
        case 2: rgb[0] = p; rgb[1] = val; rgb[2] = t; break;
        case 3: rgb[0] = p; rgb[1] = q; rgb[2] = val; break;
        case 4: rgb[0] = t; rgb[1] = p; rgb[2] = val; break;
        default: rgb[0] = val; rgb[1] = p; rgb[2] = q; break;
    }
}

/* the cell whose slot (record) is slot, or nullptr */
static const TgECell *ecell_of_slot(const TgSoupView *v, uint32_t slot)
{   uint32_t i;

    for (i = 0; i < v->necells; i++)
        if (v->ecells[i].slot == slot)
            return &v->ecells[i];
    return nullptr;
}

/* the centre of soup slot a in widget coordinates */
static void slot_xy(const TgSoupView *v, graphene_rect_t R, uint32_t a,
    double *x, double *y)
{   double sw = R.size.width / v->gw, sh = R.size.height / v->gh;

    a %= v->map.nslots;
    *x = R.origin.x + sw * ((double)(a % (uint32_t)v->gw) + 0.5);
    *y = R.origin.y + sh * ((double)(a / (uint32_t)v->gw) + 0.5);
}

/* colouring by colony, at zoom 4x and more: when a slot is 4 px or
 * more the cells of colonies of two or more outlined; the colony under
 * the pointer outlined in white, with a line from each member to its
 * founder (lines for every colony would cover the map: members lie
 * anywhere in the soup) */
static void soup_colonies(TgSoupView *v, GtkSnapshot *s,
    graphene_rect_t clip, graphene_rect_t R)
{   cairo_t *cr = gtk_snapshot_append_cairo(s, &clip);
    double sw = R.size.width / v->gw, sh = R.size.height / v->gh;
    uint32_t i;

    for (i = 0; i < v->necells; i++)
    {   const TgECell *c = &v->ecells[i];
        uint32_t a = c->addr % v->map.nslots, left = c->size;
        bool hot = v->hovered && c->colony == v->hovered;

        if (colony_size(v, c) < 2 || (!hot && sw < 4))
            continue;
        if (hot)
        {   cairo_set_source_rgba(cr, 1, 1, 1, 0.95);
            cairo_set_line_width(cr, 2);
        }
        else
        {   cairo_set_source_rgba(cr, 0, 0, 0, 0.6);
            cairo_set_line_width(cr, 1);
        }
        while (left)    /* one rectangle per row of the block */
        {   uint32_t col = a % (uint32_t)v->gw, run = (uint32_t)v->gw - col;

            if (run > left)
                run = left;
            cairo_rectangle(cr, R.origin.x + sw * col, R.origin.y + sh *
                (double)(a / (uint32_t)v->gw), sw * run, sh);
            left -= run;
            a = (a + run) % v->map.nslots;
        }
        cairo_stroke(cr);
        if (hot && c->founder != c->slot)
        {   const TgECell *f = ecell_of_slot(v, c->founder);
            double x0, y0, x1, y1;

            if (!f)
                continue;
            slot_xy(v, R, c->addr, &x0, &y0);
            slot_xy(v, R, f->addr, &x1, &y1);
            cairo_move_to(cr, x0, y0);
            cairo_line_to(cr, x1, y1);
            cairo_stroke(cr);
            cairo_arc(cr, x1, y1, fmax(2.0, sw * 0.35), 0, 2 * G_PI);
            cairo_fill(cr);
        }
    }
    cairo_destroy(cr);
}

/* how recently artifact a was used, 0 (the oldest last use of those
 * alive) to 1 (now) */
static float art_fresh(const TgSoupView *v, const TgArtifact *a)
{   uint64_t old = UINT64_MAX;
    uint32_t i;

    for (i = 0; i < v->narts; i++)
        if (!v->arts[i].aid && v->arts[i].lastuse < old)
            old = v->arts[i].lastuse;
    if (v->work <= old || a->lastuse <= old)
        return 0.0f;
    return (float)((double)(a->lastuse - old) / (double)(v->work - old));
}

/* ecology E: artifacts are in no cell's memory (the soup map shows them
 * free): each one filled in its layer's colour, more opaque the more
 * recently it was used, and hatched once a slot is 4 px or more */
static void soup_artifacts(TgSoupView *v, GtkSnapshot *s,
    graphene_rect_t clip, graphene_rect_t R)
{   cairo_t *cr = gtk_snapshot_append_cairo(s, &clip);
    double sw = R.size.width / v->gw, sh = R.size.height / v->gh;
    bool dark = dark_style();
    uint32_t i;

    for (i = 0; i < v->narts; i++)
    {   const TgArtifact *ar = &v->arts[i];
        uint32_t a = ar->addr % v->map.nslots, left = ar->size;
        float rgb[3], t = ar->aid ? 0.6f : art_fresh(v, ar);

        if (ar->aid)    /* an agora entry: its origin soup's colour */
            tg_soup_color(ar->origin, rgb);
        else
            tg_genotype_color(ar->lsize, ar->label,
                v->mode == TG_COLOR_SIZE ? TG_COLOR_SIZE : TG_COLOR_GENOTYPE,
                v->minsz, v->maxsz, rgb);
        while (left)    /* one rectangle per row of the block */
        {   uint32_t col = a % (uint32_t)v->gw, run = (uint32_t)v->gw - col;
            double x, y, w, h, d;

            if (run > left)
                run = left;
            x = R.origin.x + sw * col;
            y = R.origin.y + sh * (double)(a / (uint32_t)v->gw);
            w = sw * run;
            h = sh;
            left -= run;
            a = (a + run) % v->map.nslots;
            if (x + w < clip.origin.x || y + h < clip.origin.y ||
                x > clip.origin.x + clip.size.width ||
                y > clip.origin.y + clip.size.height)
                continue;
            cairo_set_source_rgba(cr, rgb[0], rgb[1], rgb[2],
                0.35 + 0.65 * t);
            cairo_rectangle(cr, x, y, w, h);
            cairo_fill(cr);
            if (sw < 4 && !ar->aid)     /* agora entries: always marked */
                continue;
            cairo_save(cr);
            cairo_rectangle(cr, x, y, w, h);
            cairo_clip(cr);
            if (dark)
                cairo_set_source_rgba(cr, 0, 0, 0, 0.55);
            else
                cairo_set_source_rgba(cr, 1, 1, 1, 0.7);
            cairo_set_line_width(cr, fmax(1.0, sw * 0.12));
            /* the agora's entries hatched the other way */
            for (d = ar->aid ? 0 : -h; d < (ar->aid ? w + h : w);
                d += fmax(4.0, sw * 0.6))
            {   cairo_move_to(cr, x + d, y + h);
                cairo_line_to(cr, x + d + (ar->aid ? -h : h), y);
            }
            cairo_stroke(cr);
            cairo_restore(cr);
            cairo_set_source_rgb(cr, rgb[0], rgb[1], rgb[2]);
            cairo_set_line_width(cr, 1);
            cairo_rectangle(cr, x + 0.5, y + 0.5, w - 1, h - 1);
            cairo_stroke(cr);
        }
    }
    cairo_destroy(cr);
}

/* RAM (step A7): a dashed frame around each row of the block */
static void soup_ram(TgSoupView *v, GtkSnapshot *s, graphene_rect_t clip,
    graphene_rect_t R)
{   cairo_t *cr;
    double sw = R.size.width / v->gw, sh = R.size.height / v->gh;
    uint32_t base, left = v->ram ? tg_model_ram(v->ram, &base) : 0, a;
    const double dash[] = { 4.0, 3.0 };

    if (!left || !v->map.nslots)
        return;
    cr = gtk_snapshot_append_cairo(s, &clip);
    a = base % v->map.nslots;
    if (dark_style())
        cairo_set_source_rgba(cr, 1, 1, 1, 0.8);
    else
        cairo_set_source_rgba(cr, 0, 0, 0, 0.8);
    cairo_set_line_width(cr, 1.5);
    cairo_set_dash(cr, dash, 2, 0);
    while (left)
    {   uint32_t col = a % (uint32_t)v->gw, run = (uint32_t)v->gw - col;

        if (run > left)
            run = left;
        cairo_rectangle(cr, R.origin.x + sw * col + 0.75,
            R.origin.y + sh * (double)(a / (uint32_t)v->gw) + 0.75,
            sw * run - 1.5, sh - 1.5);
        left -= run;
        a = (a + run) % v->map.nslots;
    }
    cairo_stroke(cr);
    cairo_destroy(cr);
}

/* is slot a in RAM (step A7)? */
static bool soup_in_ram(const TgSoupView *v, uint64_t a)
{   uint32_t base, n = v->ram ? tg_model_ram(v->ram, &base) : 0;

    return n && a >= base && a < (uint64_t)base + n;
}

/* ecology E, live: each transfer by take as an arc from the source to
 * the destination, coloured by the source class (cell blue, artifact
 * orange, dead code grey), dashed for the sham, fading out over
 * TG_TRANSFER_US */
static void soup_transfers(TgSoupView *v, GtkSnapshot *s,
    graphene_rect_t clip, graphene_rect_t R)
{   static const double col[3][3] = { { 0.20, 0.55, 1.00 },
        { 1.00, 0.55, 0.10 }, { 0.60, 0.60, 0.60 } };
    const double dash[] = { 4.0, 3.0 };
    gint64 now = g_get_monotonic_time();
    const TgTransfer *t;
    uint32_t n, k;
    cairo_t *cr;

    if (!v->model || !(t = tg_model_transfers(v->model, &n)) || !n)
        return;
    cr = gtk_snapshot_append_cairo(s, &clip);
    cairo_set_line_width(cr, 1.5);
    for (k = 0; k < n; k++)
    {   double x0, y0, x1, y1, mx, my, dx, dy, a;
        const double *c = col[t[k].cls < 3 ? t[k].cls : 2];

        a = 1.0 - (double)(now - t[k].at) / TG_TRANSFER_US;
        if (a <= 0)
            continue;
        slot_xy(v, R, t[k].src, &x0, &y0);
        slot_xy(v, R, t[k].dst, &x1, &y1);
        dx = x1 - x0;
        dy = y1 - y0;
        mx = (x0 + x1) / 2 - dy * 0.25;     /* bulge to one side */
        my = (y0 + y1) / 2 + dx * 0.25;
        cairo_set_source_rgba(cr, c[0], c[1], c[2], 0.9 * a);
        cairo_set_dash(cr, dash, t[k].sham ? 2 : 0, 0);
        cairo_move_to(cr, x0, y0);
        cairo_curve_to(cr, mx, my, mx, my, x1, y1);
        cairo_stroke(cr);
        cairo_arc(cr, x1, y1, 2.5, 0, 2 * G_PI);
        cairo_fill(cr);
    }
    cairo_destroy(cr);
}

/* ecology E, live: each trial by try as a ring at the trying cell,
 * green when the code offered a task, white otherwise, dashed for the
 * sham, shrinking and fading over TG_TRIAL_US */
static void soup_trials(TgSoupView *v, GtkSnapshot *s,
    graphene_rect_t clip, graphene_rect_t R)
{   const double dash[] = { 2.0, 2.0 };
    gint64 now = g_get_monotonic_time();
    const TgTrial *t;
    uint32_t n, k;
    cairo_t *cr = nullptr;

    if (!v->model || !(t = tg_model_trials(v->model, &n)))
        return;
    for (k = n; k-- > 0;)
    {   double x, y, a = 1.0 - (double)(now - t[k].at) / TG_TRIAL_US;

        if (a <= 0)
            break;     /* older ones are older still */
        if (!cr)
        {   cr = gtk_snapshot_append_cairo(s, &clip);
            cairo_set_line_width(cr, 1.5);
        }
        slot_xy(v, R, t[k].cell, &x, &y);
        if (t[k].mask)
            cairo_set_source_rgba(cr, 0.25, 0.85, 0.35, 0.95 * a);
        else
            cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.6 * a);
        cairo_set_dash(cr, dash, t[k].sham ? 2 : 0, 0);
        cairo_arc(cr, x, y, 2.0 + 6.0 * a, 0, 2 * G_PI);
        cairo_stroke(cr);
    }
    if (cr)
        cairo_destroy(cr);
}

/* the newest trial is still flashing */
static bool trials_fresh(const TgModel *m)
{   uint32_t n;
    const TgTrial *t = tg_model_trials(m, &n);

    return n && g_get_monotonic_time() - t[n - 1].at <= TG_TRIAL_US;
}

/* keep redrawing while transfers and trials fade */
static gboolean soup_tick(GtkWidget *w, GdkFrameClock *fc, void *data)
{   TgSoupView *v = TG_SOUP_VIEW(w);
    uint32_t n = 0;

    (void)fc;
    (void)data;
    if (v->model && v->tex)
    {   tg_model_transfers(v->model, &n);
        if (trials_fresh(v->model))
            n++;
        if (n || v->arcs)
            gtk_widget_queue_draw(w);
        v->arcs = n > 0;
    }
    return G_SOURCE_CONTINUE;
}

static void soup_snapshot(GtkWidget *w, GtkSnapshot *s)
{   TgSoupView *v = TG_SOUP_VIEW(w);
    float a = widget_aspect(w);

    if (v->slotpx && fabsf(logf(a / v->aspect)) > 0.08f)
        soup_build(v, a);
    if (v->tex)
    {   graphene_rect_t clip, R = soup_rect(v, &clip);

        gtk_snapshot_push_clip(s, &clip);
        gtk_snapshot_append_scaled_texture(s, v->tex,
            GSK_SCALING_FILTER_NEAREST, &R);
        if (v->code.n && soup_slotpx(v) >= 8)
            soup_code(v, s, clip, R);
        if (v->narts)
            soup_artifacts(v, s, clip, R);
        soup_ram(v, s, clip, R);
        if (v->mode == TG_COLOR_COLONIES && v->colsize && v->zoom >= 4)
            soup_colonies(v, s, clip, R);
        if (v->nips && soup_slotpx(v) >= 4)
            soup_ips(v, s, clip, R);
        soup_transfers(v, s, clip, R);
        soup_trials(v, s, clip, R);
        gtk_snapshot_pop(s);
    }
}

/* the slot under widget point x, y; -1 outside the grid */
static int64_t soup_slot(TgSoupView *v, double x, double y)
{   graphene_rect_t r, R;
    int64_t cx, cy, slot;

    if (!v->map.nslots)
        return -1;
    R = soup_rect(v, &r);
    if (x < r.origin.x || y < r.origin.y || x >= r.origin.x + r.size.width ||
        y >= r.origin.y + r.size.height)
        return -1;
    cx = (int64_t)((x - R.origin.x) / R.size.width * v->gw);
    cy = (int64_t)((y - R.origin.y) / R.size.height * v->gh);
    if (cx < 0 || cy < 0 || cx >= v->gw || cy >= v->gh)
        return -1;
    slot = cy * v->gw + cx;
    return slot < v->map.nslots ? slot : -1;
}

/* the EMAP cell whose memory or daughter memory holds slot */
static const TgECell *soup_ecell(TgSoupView *v, uint64_t slot)
{   uint32_t i;

    for (i = 0; i < v->necells; i++)
    {   const TgECell *c = &v->ecells[i];

        if ((slot >= c->addr && slot < (uint64_t)c->addr + c->size) ||
            (c->dsize && slot >= c->daddr &&
            slot < (uint64_t)c->daddr + c->dsize))
            return c;
    }
    return nullptr;
}

/* the artifact whose memory holds slot */
static const TgArtifact *soup_art(TgSoupView *v, uint64_t slot)
{   uint32_t i;

    for (i = 0; i < v->narts; i++)
    {   const TgArtifact *a = &v->arts[i];
        uint64_t k = (slot + v->map.nslots - a->addr) % v->map.nslots;

        if (k < a->size)
            return a;
    }
    return nullptr;
}

/* "NOT, XOR" ("-" for none); with rewarded, those outside it marked */
static char *task_list(uint32_t mask, uint32_t rewarded)
{   GString *s = g_string_new(nullptr);
    int t;

    for (t = 0; t < TG_NTASK; t++)
        if (mask & (1u << t))
            g_string_append_printf(s, "%s%s%s", s->len ? ", " : "",
                tg_task_names[t], rewarded && !(rewarded & (1u << t)) ?
                " (not rewarded now)" : "");
    if (!s->len)
        g_string_append(s, "-");
    return g_string_free(s, false);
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
    if (!e && soup_art(v, (uint64_t)slot) && soup_art(v, (uint64_t)slot)->aid)
    {   const TgArtifact *a = soup_art(v, (uint64_t)slot);

        text = g_strdup_printf("slot %" G_GINT64_FORMAT ": agora entry %u "
            "from soup %u\nat %u, size %u, used %u time%s here\n"
            "click: its code in the genome view", slot, a->aid, a->origin,
            a->addr, a->size, a->uses, a->uses == 1 ? "" : "s");
    }
    else if (!e && soup_art(v, (uint64_t)slot))
    {   const TgArtifact *a = soup_art(v, (uint64_t)slot);

        text = g_strdup_printf("slot %" G_GINT64_FORMAT ": artifact %u, "
            "laid by %04u%s%s\nat %u, size %u, used %u time%s\n"
            "age %.2f M work units, last use %.2f M ago\n"
            "click: its code in the genome view", slot, a->serial,
            a->lsize, a->label, soup_in_ram(v, a->addr) ? ", in RAM" : "",
            a->addr, a->size, a->uses,
            a->uses == 1 ? "" : "s",
            v->work > a->laid ? (double)(v->work - a->laid) / 1e6 : 0.0,
            v->work > a->lastuse ? (double)(v->work - a->lastuse) / 1e6 :
            0.0);
    }
    else if (!e && soup_in_ram(v, (uint64_t)slot))
        text = g_strdup_printf("slot %" G_GINT64_FORMAT ": RAM, free",
            slot);
    else if (!e)
        text = g_strdup_printf("slot %" G_GINT64_FORMAT ": free", slot);
    else if (v->world && soup_ecell(v, (uint64_t)slot))
    {   const TgKey *k = &v->map.dict[(e & ~0x80000000u) - 1];
        const TgECell *c = soup_ecell(v, (uint64_t)slot);
        char *own = task_list(c->done, 0), *cnt = task_list(c->merit,
            v->rewarded), *col;
        uint32_t n = colony_size(v, c);

        if (n >= 2 && c->founder == c->slot)
            col = g_strdup_printf("\ncolony %u: %u cells, this is the "
                "founder", c->colony, n);
        else if (n >= 2)
        {   const TgECell *f = ecell_of_slot(v, c->founder);

            col = f ? g_strdup_printf("\ncolony %u: %u cells, founder at %u",
                c->colony, n, f->addr) : g_strdup_printf("\ncolony %u: %u "
                "cells", c->colony, n);
        }
        else
            col = g_strdup(c->colony ? "\ncolony of one" : "");
        text = g_strdup_printf("slot %" G_GINT64_FORMAT ": %04u%s%s\n"
            "cell at %u, size %u, %u CPU%s\n"
            "tasks done: %s\ncounted: %s%s%s", slot, k->size, k->label,
            (e & 0x80000000u) ? " (daughter memory)" : "", c->addr,
            c->size, c->ncpu, c->ncpu == 1 ? "" : "s", own, cnt,
            n >= 2 ? " (the colony's union)" : "", col);
        g_free(own);
        g_free(cnt);
        g_free(col);
    }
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
    if (v->code.n && v->model)
    {   uint32_t k = (uint32_t)(((uint64_t)slot + v->map.nslots -
            v->code.addr) % v->map.nslots);

        if (k < v->code.n)
        {   char *t2 = g_strdup_printf("%s\ninstruction: %s", text,
                tg_model_mnemonic(v->model, v->code.ops[k]));
            g_free(text);
            text = t2;
        }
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
    if (v->dragged)
        return;
    if (n == 2)
    {   v->zoom = 1.0f;
        v->ox = v->oy = 0.0f;
        gtk_widget_queue_draw(GTK_WIDGET(v));
        return;
    }
    if (slot >= 0 && !v->map.slots[slot] && v->pick_art &&
        soup_art(v, (uint64_t)slot))
    {   v->pick_art(soup_art(v, (uint64_t)slot)->slot, v->pick_art_data);
        return;
    }
    if (slot < 0 || !v->pick || !(e = v->map.slots[slot]))
        return;
    v->pick(&v->map.dict[(e & ~0x80000000u) - 1], v->pick_data);
}

static void soup_motion(GtkEventControllerMotion *c, double x, double y,
    void *data)
{   TgSoupView *v = data;

    (void)c;
    v->px = x;
    v->py = y;
    if (v->mode == TG_COLOR_COLONIES && v->colsize && v->zoom >= 4)
    {   int64_t slot = soup_slot(v, x, y);
        const TgECell *e = slot < 0 ? nullptr : soup_ecell(v,
            (uint64_t)slot);
        uint32_t h = e && colony_size(v, e) >= 2 ? e->colony : 0;

        if (h != v->hovered)
        {   v->hovered = h;
            gtk_widget_queue_draw(GTK_WIDGET(v));
        }
    }
}

/* the wheel zooms about the pointer */
static gboolean soup_scroll(GtkEventControllerScroll *c, double dx,
    double dy, void *data)
{   TgSoupView *v = data;
    graphene_rect_t R;
    float fx, fy, z;

    (void)c;
    (void)dx;
    if (!v->tex || dy == 0)
        return false;
    R = soup_rect(v, nullptr);
    fx = (float)((v->px - R.origin.x) / R.size.width);
    fy = (float)((v->py - R.origin.y) / R.size.height);
    z = v->zoom * (dy < 0 ? 1.25f : 0.8f);
    z = fminf(z, soup_maxzoom(v));
    v->zoom = z;
    R = soup_rect(v, nullptr);
    {   graphene_rect_t r = fit(GTK_WIDGET(v), v->gw, v->gh);
        float W = r.size.width * z, H = r.size.height * z;

        /* keep the point under the pointer where it is */
        v->ox = (r.origin.x - ((float)v->px - fx * W)) / W;
        v->oy = (r.origin.y - ((float)v->py - fy * H)) / H;
    }
    soup_clamp(v);
    gtk_widget_queue_draw(GTK_WIDGET(v));
    if (v->moved)
        v->moved(v->moved_data);
    return true;
}

static void soup_drag_end(GtkGestureDrag *g, double dx, double dy,
    void *data)
{   TgSoupView *v = data;

    (void)g;
    (void)dx;
    (void)dy;
    if (v->dragged && v->moved)
        v->moved(v->moved_data);
}

static void soup_drag_begin(GtkGestureDrag *g, double x, double y,
    void *data)
{   TgSoupView *v = data;

    (void)g;
    (void)x;
    (void)y;
    v->ox0 = v->ox;
    v->oy0 = v->oy;
    v->dragged = false;
}

static void soup_drag_update(GtkGestureDrag *g, double dx, double dy,
    void *data)
{   TgSoupView *v = data;
    graphene_rect_t R;

    (void)g;
    if (fabs(dx) + fabs(dy) > 3)
        v->dragged = true;
    if (v->zoom <= 1.0f || !v->tex)
        return;
    R = soup_rect(v, nullptr);
    v->ox = v->ox0 - (float)(dx / R.size.width);
    v->oy = v->oy0 - (float)(dy / R.size.height);
    soup_clamp(v);
    gtk_widget_queue_draw(GTK_WIDGET(v));
}

void tg_soup_view_on_view(TgSoupView *v, void (*moved)(void *data),
    void *data)
{   v->moved = moved;
    v->moved_data = data;
}

void tg_soup_view_set_model(TgSoupView *v, const TgModel *m)
{   v->model = v->ram = m;
}

/* the model whose RAM the map frames, without its live transfers (the
 * maps of the All soups page) */
void tg_soup_view_set_ram_model(TgSoupView *v, const TgModel *m)
{   v->ram = m;
}

void tg_soup_view_set_zoom(TgSoupView *v, float zoom, float fx, float fy)
{   v->zoom = zoom;
    soup_clamp(v);
    v->ox = fx - 0.5f / v->zoom;
    v->oy = fy - 0.5f / v->zoom;
    soup_clamp(v);
    gtk_widget_queue_draw(GTK_WIDGET(v));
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
{   GtkGesture *g = gtk_gesture_click_new(), *d = gtk_gesture_drag_new();
    GtkEventController *sc = gtk_event_controller_scroll_new(
        GTK_EVENT_CONTROLLER_SCROLL_VERTICAL),
        *mo = gtk_event_controller_motion_new();

    gtk_widget_set_has_tooltip(GTK_WIDGET(v), true);
    g_signal_connect(v, "query-tooltip", G_CALLBACK(soup_tooltip), nullptr);
    g_signal_connect(g, "released", G_CALLBACK(soup_click), v);
    gtk_widget_add_controller(GTK_WIDGET(v), GTK_EVENT_CONTROLLER(g));
    g_signal_connect(d, "drag-begin", G_CALLBACK(soup_drag_begin), v);
    g_signal_connect(d, "drag-update", G_CALLBACK(soup_drag_update), v);
    g_signal_connect(d, "drag-end", G_CALLBACK(soup_drag_end), v);
    gtk_widget_add_controller(GTK_WIDGET(v), GTK_EVENT_CONTROLLER(d));
    g_signal_connect(sc, "scroll", G_CALLBACK(soup_scroll), v);
    gtk_widget_add_controller(GTK_WIDGET(v), sc);
    g_signal_connect(mo, "motion", G_CALLBACK(soup_motion), v);
    gtk_widget_add_controller(GTK_WIDGET(v), mo);
    gtk_widget_add_tick_callback(GTK_WIDGET(v), soup_tick, nullptr,
        nullptr);
    v->zoom = 1.0f;
    gtk_widget_set_hexpand(GTK_WIDGET(v), true);
    gtk_widget_set_vexpand(GTK_WIDGET(v), true);
    gtk_widget_set_size_request(GTK_WIDGET(v), 160, 100);
    v->aspect = 1.5f;
}

GtkWidget *tg_soup_view_new(void)
{   return g_object_new(TG_TYPE_SOUP_VIEW, nullptr);
}

void tg_soup_view_on_pick(TgSoupView *v,
    void (*pick)(const TgKey *key, void *data), void *data)
{   v->pick = pick;
    v->pick_data = data;
}

void tg_soup_view_on_pick_artifact(TgSoupView *v,
    void (*pick)(uint32_t slot, void *data), void *data)
{   v->pick_art = pick;
    v->pick_art_data = data;
}

/* world W: every used slot by the tasks of the cell that owns it (those
 * that count: the colony's union with colonies on); grey where the cell
 * map has no cell (it may be a round older than the soup map). With
 * colonies (ecology E), by colony instead: the cells of colonies of two
 * or more in the colony's colour, the others grey. */
static void paint_tasks(TgSoupView *v, const TgSoupMap *m, uint8_t *px,
    const TgKey *sel, bool dark, bool colonies)
{   float grey[3];
    uint32_t i, a;

    tg_task_color(0, dark, grey);
    for (i = 0; i < m->nslots; i++)
        if (m->slots[i])
            for (a = 0; a < 3; a++)
                px[3 * (size_t)i + a] = (uint8_t)lrintf(255.0f * grey[a]);
    for (i = 0; i < v->necells; i++)
    {   const TgECell *c = &v->ecells[i];
        float rgb[3];
        uint8_t col[3], dau[3];
        uint32_t s, e;

        if (!colonies)
            tg_task_color(c->merit, dark, rgb);
        else if (colony_size(v, c) >= 2)
            colony_color(c->colony, dark, rgb);
        else
            memcpy(rgb, grey, sizeof grey);
        for (a = 0; a < 3; a++)
        {   col[a] = (uint8_t)lrintf(255.0f * rgb[a]);
            dau[a] = (uint8_t)lrintf(255.0f * rgb[a] * 0.62f);
        }
        for (s = 0; s < c->size; s++)
        {   e = (c->addr + s) % m->nslots;
            memcpy(px + 3 * (size_t)e, col, 3);
        }
        for (s = 0; s < c->dsize; s++)
        {   e = (c->daddr + s) % m->nslots;
            memcpy(px + 3 * (size_t)e, dau, 3);
        }
    }
    /* a selected genotype: the rest dimmed, as in the other modes */
    if (sel && sel->size)
        for (i = 0; i < m->nslots; i++)
        {   uint32_t gi = m->slots[i] & ~0x80000000u;

            if (gi && gi <= m->ngeno && (m->dict[gi - 1].size != sel->size ||
                memcmp(m->dict[gi - 1].label, sel->label, 3)))
                for (a = 0; a < 3; a++)
                {   uint8_t *p = px + 3 * (size_t)i + a;
                    *p = dark ? (uint8_t)(*p * 0.3f) :
                        (uint8_t)(255 - (255 - *p) * 0.35f);
                }
        }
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
    if (view->code && view->code->n)
    {   v->code = *view->code;
        v->code.ops = g_memdup2(view->code->ops, view->code->n);
    }
    if (view->emap)
    {   v->world = true;
        v->necells = view->emap->ncells;
        v->ecells = g_memdup2(view->emap->cells, (v->necells ? v->necells :
            1) * sizeof *v->ecells);
        v->rewarded = view->world ? view->world->rewarded : 0;
        v->nips = view->emap->nips;
        v->ips = g_memdup2(view->emap->ips, (v->nips ? v->nips : 1) *
            sizeof *v->ips);
        v->narts = view->emap->nart;
        v->arts = g_memdup2(view->emap->arts, (v->narts ? v->narts : 1) *
            sizeof *v->arts);
        v->work = view->emap->work;
        if (view->world && (view->world->eco & 2u))
        {   v->colsize = g_hash_table_new(g_direct_hash, g_direct_equal);
            for (i = 0; i < v->necells; i++)
            {   gpointer key = GUINT_TO_POINTER(v->ecells[i].colony);

                g_hash_table_insert(v->colsize, key, GUINT_TO_POINTER(
                    GPOINTER_TO_UINT(g_hash_table_lookup(v->colsize, key))
                    + 1));
            }
        }
    }
    v->mode = mode;
    v->hovered = 0;

    for (i = 0; i < m->ngeno; i++)
    {   if (m->dict[i].size < minsz)
            minsz = m->dict[i].size;
        if (m->dict[i].size > maxsz)
            maxsz = m->dict[i].size;
    }
    v->minsz = minsz;
    v->maxsz = maxsz;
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
    px = g_malloc0((size_t)m->nslots * 3);
    for (i = 0; i < m->nslots; i++)
    {   uint32_t e = m->slots[i], gi = (e & ~0x80000000u);
        uint8_t *p = px + 3 * (size_t)i;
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
    }
    if (mode == TG_COLOR_TASKS && v->world)  /* else by genotype */
        paint_tasks(v, m, px, sel, dark, false);
    else if (mode == TG_COLOR_COLONIES && v->colsize)
        paint_tasks(v, m, px, sel, dark, true);
    v->slotpx = px;
    soup_build(v, widget_aspect(GTK_WIDGET(v)));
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

/* ---- world W: tasks over time ---- */

struct _TgTaskView
{   GtkWidget parent;
    GdkTexture *tex;
    int tw;                      /* columns */
    double now_x;                /* 0..1, the current instant; < 0 none */
    uint32_t rewarded;           /* at the latest sample shown */
};

G_DEFINE_FINAL_TYPE(TgTaskView, tg_task_view, GTK_TYPE_WIDGET)

static void task_snapshot(GtkWidget *w, GtkSnapshot *s)
{   TgTaskView *v = TG_TASK_VIEW(w);
    float W = (float)gtk_widget_get_width(w),
        H = (float)gtk_widget_get_height(w), rh;
    graphene_rect_t r = GRAPHENE_RECT_INIT(POP_LEFT, 1, W - POP_LEFT - 4,
        H - 2);
    GdkRGBA fg;
    int t;

    if (!v->tex || r.size.width < 10 || r.size.height < 9)
        return;
    gtk_widget_get_color(w, &fg);
    gtk_snapshot_append_scaled_texture(s, v->tex, GSK_SCALING_FILTER_NEAREST,
        &r);
    rh = r.size.height / TG_NTASK;
    for (t = 0; t < TG_NTASK; t++)
    {   PangoLayout *l = gtk_widget_create_pango_layout(w,
            tg_task_names[t]);
        PangoAttrList *at = pango_attr_list_new();
        GdkRGBA c = fg;
        int lw, lh;

        pango_attr_list_insert(at, pango_attr_scale_new(0.7));
        pango_layout_set_attributes(l, at);
        pango_attr_list_unref(at);
        pango_layout_get_pixel_size(l, &lw, &lh);
        if (!(v->rewarded & (1u << t)))
            c.alpha *= 0.45f;
        gtk_snapshot_save(s);
        gtk_snapshot_translate(s, &GRAPHENE_POINT_INIT(
            POP_LEFT - 3 - (float)lw, r.origin.y + rh * (float)t +
            (rh - (float)lh) / 2));
        gtk_snapshot_append_layout(s, l, &c);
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

static void task_dispose(GObject *o)
{   g_clear_object(&TG_TASK_VIEW(o)->tex);
    G_OBJECT_CLASS(tg_task_view_parent_class)->dispose(o);
}

static void tg_task_view_class_init(TgTaskViewClass *c)
{   G_OBJECT_CLASS(c)->dispose = task_dispose;
    GTK_WIDGET_CLASS(c)->snapshot = task_snapshot;
}

static void tg_task_view_init(TgTaskView *v)
{   v->now_x = -1;
    gtk_widget_set_hexpand(GTK_WIDGET(v), true);
    gtk_widget_set_size_request(GTK_WIDGET(v), 300, 90);
    gtk_widget_set_tooltip_text(GTK_WIDGET(v),
        "Share of live cells credited with each task over time; tasks "
        "outside the rewarded set of the time are dimmed");
}

GtkWidget *tg_task_view_new(void)
{   return g_object_new(TG_TYPE_TASK_VIEW, nullptr);
}

void tg_task_view_set(TgTaskView *v, const TgModel *m, uint64_t now)
{   uint32_t n = tg_model_ntask(m), i;
    uint8_t *px;
    int x, t;

    g_clear_object(&v->tex);
    v->now_x = -1;
    v->rewarded = 0;
    if (!n)
    {   gtk_widget_queue_draw(GTK_WIDGET(v));
        return;
    }
    v->tw = (int)(n < 1000 ? n : 1000);
    px = g_malloc0((size_t)v->tw * TG_NTASK * 4);
    for (x = 0; x < v->tw; x++)
    {   uint32_t a = (uint32_t)((uint64_t)x * n / (uint32_t)v->tw),
            b = (uint32_t)((uint64_t)(x + 1) * n / (uint32_t)v->tw);
        const TgTaskPoint *last;

        if (b <= a)
            b = a + 1;
        last = tg_model_task(m, b - 1);
        for (t = 0; t < TG_NTASK; t++)
        {   double sum = 0;
            uint8_t *p = px + 4 * ((size_t)t * (size_t)v->tw + (size_t)x);

            for (i = a; i < b; i++)
            {   const TgTaskPoint *s = tg_model_task(m, i);
                if (s->ncells)
                    sum += (double)s->tasks[t] / s->ncells;
            }
            sum /= (b - a);
            ramp(sum > 0 ? (float)sqrt(sum) * 0.92f + 0.08f : 0.0f, p);
            if (!(last->rewarded & (1u << t)))
            {   p[0] = (uint8_t)(p[0] / 2);
                p[1] = (uint8_t)(p[1] / 2);
                p[2] = (uint8_t)(p[2] / 2);
            }
            p[3] = 255;
        }
        if (now && tg_model_task(m, a)->inst <= now &&
            (b >= n || tg_model_task(m, b)->inst > now))
            v->now_x = ((double)x + 0.5) / v->tw;
        if (!now || tg_model_task(m, a)->inst <= now)
            v->rewarded = last->rewarded;
    }
    v->tex = texture_rgba(px, v->tw, TG_NTASK);
    g_free(px);
    gtk_widget_queue_draw(GTK_WIDGET(v));
}

/* ---- multi-soup: soup colours, population lines, migration matrix ---- */

void tg_soup_color(uint32_t i, float rgb[3])
{   /* well-separated hues, then the same at a lighter value */
    static const float hue[8] = { 0.58f, 0.08f, 0.33f, 0.92f, 0.75f,
        0.15f, 0.47f, 0.0f };

    hsv(hue[i % 8], 0.70f, i < 8 ? 0.85f : 0.65f, rgb);
}

static void text_at(GtkWidget *w, GtkSnapshot *s, float x, float y,
    const char *t, const GdkRGBA *c)
{   PangoLayout *l = gtk_widget_create_pango_layout(w, t);

    gtk_snapshot_save(s);
    gtk_snapshot_translate(s, &GRAPHENE_POINT_INIT(x, y));
    gtk_snapshot_append_layout(s, l, c);
    gtk_snapshot_restore(s);
    g_object_unref(l);
}

typedef struct
{   uint32_t n;
    float *x, *y;                /* million instructions, cells */
} Series;

struct _TgLinesView
{   GtkWidget parent;
    Series s[TG_MAXSOUPS];
    uint32_t nser;
    int focus;
};

G_DEFINE_FINAL_TYPE(TgLinesView, tg_lines_view, GTK_TYPE_WIDGET)

static void lines_clear(TgLinesView *v)
{   uint32_t i;

    for (i = 0; i < v->nser; i++)
    {   g_free(v->s[i].x);
        g_free(v->s[i].y);
    }
    memset(v->s, 0, sizeof v->s);
    v->nser = 0;
}

static void lines_snapshot(GtkWidget *w, GtkSnapshot *snap)
{   TgLinesView *v = TG_LINES_VIEW(w);
    float W = (float)gtk_widget_get_width(w),
        H = (float)gtk_widget_get_height(w), xmax = 0, ymax = 1;
    float L = 44, R = 8, T = 6, B = 20;
    GdkRGBA fg, grid = { 0.5f, 0.5f, 0.5f, 0.3f };
    uint32_t i, k;
    char t[32];

    gtk_widget_get_color(w, &fg);
    for (i = 0; i < v->nser; i++)
        for (k = 0; k < v->s[i].n; k++)
        {   xmax = fmaxf(xmax, v->s[i].x[k]);
            ymax = fmaxf(ymax, v->s[i].y[k]);
        }
    if (W < L + R + 20 || H < T + B + 20)
        return;
    ymax *= 1.1f;
    gtk_snapshot_append_color(snap, &grid,
        &GRAPHENE_RECT_INIT(L, H - B, W - L - R, 1));
    gtk_snapshot_append_color(snap, &grid,
        &GRAPHENE_RECT_INIT(L, T, 1, H - T - B));
    g_snprintf(t, sizeof t, "%.0f", ymax);
    text_at(w, snap, 2, T - 2, t, &fg);
    text_at(w, snap, 2, H - B - 16, "cells", &fg);
    if (xmax >= 10)
        g_snprintf(t, sizeof t, "%.0fM", xmax);
    else if (xmax >= 1)
        g_snprintf(t, sizeof t, "%.1fM", xmax);
    else
        g_snprintf(t, sizeof t, "%.0fk", xmax * 1000);
    text_at(w, snap, W - R - 48, H - B + 2, t, &fg);
    for (i = 0; i < v->nser; i++)
    {   GskPathBuilder *pb;
        GskPath *path;
        GskStroke *st;
        float rgb[3];
        GdkRGBA c;

        if (v->s[i].n < 2 || xmax <= 0)
            continue;
        pb = gsk_path_builder_new();
        for (k = 0; k < v->s[i].n; k++)
        {   float px = L + (W - L - R) * v->s[i].x[k] / xmax,
                py = (H - B) - (H - T - B) * v->s[i].y[k] / ymax;
            if (k)
                gsk_path_builder_line_to(pb, px, py);
            else
                gsk_path_builder_move_to(pb, px, py);
        }
        path = gsk_path_builder_free_to_path(pb);
        st = gsk_stroke_new((int)i == v->focus ? 2.5f : 1.2f);
        tg_soup_color(i, rgb);
        c = (GdkRGBA){ rgb[0], rgb[1], rgb[2], 1 };
        gtk_snapshot_append_stroke(snap, path, st, &c);
        gsk_stroke_free(st);
        gsk_path_unref(path);
    }
}

static void lines_dispose(GObject *o)
{   lines_clear(TG_LINES_VIEW(o));
    G_OBJECT_CLASS(tg_lines_view_parent_class)->dispose(o);
}

static void tg_lines_view_class_init(TgLinesViewClass *c)
{   G_OBJECT_CLASS(c)->dispose = lines_dispose;
    GTK_WIDGET_CLASS(c)->snapshot = lines_snapshot;
}

static void tg_lines_view_init(TgLinesView *v)
{   v->focus = -1;
    gtk_widget_set_hexpand(GTK_WIDGET(v), true);
    gtk_widget_set_size_request(GTK_WIDGET(v), 300, 220);
    gtk_widget_set_tooltip_text(GTK_WIDGET(v),
        "Cells in every soup over time (million instructions)");
}

GtkWidget *tg_lines_view_new(void)
{   return g_object_new(TG_TYPE_LINES_VIEW, nullptr);
}

void tg_lines_view_set(TgLinesView *v, TgModel *const *models, uint32_t n,
    int focus)
{   uint32_t i, k;

    lines_clear(v);
    v->focus = focus;
    for (i = 0; i < n && i < TG_MAXSOUPS; i++)
    {   uint32_t m = tg_model_nhist(models[i]);

        v->s[i].n = m;
        v->s[i].x = g_new(float, m ? m : 1);
        v->s[i].y = g_new(float, m ? m : 1);
        for (k = 0; k < m; k++)
        {   const TgHistPoint *h = tg_model_hist(models[i], k);
            v->s[i].x[k] = (float)((double)h->inst / 1e6);
            v->s[i].y[k] = (float)h->ncells;
        }
    }
    v->nser = n < TG_MAXSOUPS ? n : TG_MAXSOUPS;
    gtk_widget_queue_draw(GTK_WIDGET(v));
}

struct _TgMatrixView
{   GtkWidget parent;
    uint32_t n;
    double v[TG_MAXSOUPS * TG_MAXSOUPS];
    int focus;
};

G_DEFINE_FINAL_TYPE(TgMatrixView, tg_matrix_view, GTK_TYPE_WIDGET)

static void matrix_snapshot(GtkWidget *w, GtkSnapshot *snap)
{   TgMatrixView *m = TG_MATRIX_VIEW(w);
    float W = (float)gtk_widget_get_width(w),
        H = (float)gtk_widget_get_height(w), L = 34, T = 40, cell;
    double vmax = 0;
    GdkRGBA fg, dim = { 0.5f, 0.5f, 0.5f, 0.25f };
    uint32_t i, j;
    char t[32];

    if (!m->n)
        return;
    gtk_widget_get_color(w, &fg);
    for (i = 0; i < m->n * m->n; i++)
        vmax = fmax(vmax, m->v[i]);
    cell = fminf((W - L - 4) / (float)m->n, (H - T - 4) / (float)m->n);
    if (cell < 6)
        return;
    text_at(w, snap, 2, 2, "from ↓ to →", &fg);
    for (i = 0; i < m->n; i++)
    {   float rgb[3];
        GdkRGBA c;

        tg_soup_color(i, rgb);
        c = (GdkRGBA){ rgb[0], rgb[1], rgb[2], 1 };
        g_snprintf(t, sizeof t, "s%u", i);
        text_at(w, snap, 4, T + cell * (float)i + cell / 2 - 9, t, &c);
        text_at(w, snap, L + cell * (float)i + cell / 2 - 8, T - 18, t, &c);
        for (j = 0; j < m->n; j++)
        {   graphene_rect_t r = GRAPHENE_RECT_INIT(L + cell * (float)j + 1,
                T + cell * (float)i + 1, cell - 2, cell - 2);
            double x = m->v[i * m->n + j];

            if (i == j)
                gtk_snapshot_append_color(snap, &dim, &r);
            else
            {   float k = vmax > 0 ? (float)(x / vmax) : 0;
                GdkRGBA a = { rgb[0], rgb[1], rgb[2], 0.12f + 0.78f * k };

                gtk_snapshot_append_color(snap, &a, &r);
                if (cell >= 22)
                {   g_snprintf(t, sizeof t, "%.0f", x);
                    text_at(w, snap, r.origin.x + 3, r.origin.y + 2, t, &fg);
                }
            }
        }
    }
}

static void tg_matrix_view_class_init(TgMatrixViewClass *c)
{   GTK_WIDGET_CLASS(c)->snapshot = matrix_snapshot;
}

static void tg_matrix_view_init(TgMatrixView *v)
{   v->focus = -1;
    gtk_widget_set_size_request(GTK_WIDGET(v), 260, 240);
    gtk_widget_set_tooltip_text(GTK_WIDGET(v),
        "Migrants from soup (row) to soup (column) in the last interval");
}

GtkWidget *tg_matrix_view_new(void)
{   return g_object_new(TG_TYPE_MATRIX_VIEW, nullptr);
}

void tg_matrix_view_set(TgMatrixView *v, uint32_t n, const double *vals,
    int focus)
{   v->n = n < TG_MAXSOUPS ? n : TG_MAXSOUPS;
    v->focus = focus;
    memcpy(v->v, vals, sizeof(double) * v->n * v->n);
    gtk_widget_queue_draw(GTK_WIDGET(v));
}

/* ---- the agora (multi-soup, step A4) ---- */

struct _TgAgoraView
{   GtkWidget parent;
    TgAgora a;                   /* the first soup's frame, entries copied */
    uint32_t *uses;              /* per entry: every soup's uses this epoch */
    uint64_t *usesum;            /* and in the run */
};

G_DEFINE_FINAL_TYPE(TgAgoraView, tg_agora_view, GTK_TYPE_WIDGET)

#define AG_TOP 20.0f             /* the caption */
#define AG_BAR 24.0f             /* the block */
#define AG_GAP 4.0f
#define AG_SHARE 10.0f           /* the shares */

static void agora_snapshot(GtkWidget *w, GtkSnapshot *snap)
{   TgAgoraView *v = TG_AGORA_VIEW(w);
    const TgAgora *a = &v->a;
    float W = (float)gtk_widget_get_width(w), x, sx;
    GdkRGBA fg, dim = { 0.5f, 0.5f, 0.5f, 0.18f },
        white = { 1, 1, 1, 0.9f };
    uint64_t umax = 0, run = 0;
    uint32_t k, s, total = 0;
    char t[240];

    if (!a->size || W < 40)
        return;
    gtk_widget_get_color(w, &fg);
    for (k = 0; k < a->n; k++)
    {   umax = a->ent[k].u > umax ? a->ent[k].u : umax;
        total += v->uses[k];
        run += v->usesum[k];
    }
    g_snprintf(t, sizeof t, "Agora%s: %u entries in %u slots · %u promoted, "
        "%u duplicates, %u evicted · uses: %u this epoch, %" G_GUINT64_FORMAT
        " in the run · barrier %u", a->sham ? " (sham)" : "", a->n, a->size,
        a->promo, a->dup, a->evict, total, run, a->barrier);
    text_at(w, snap, 0, 0, t, &fg);
    gtk_snapshot_append_color(snap, &dim,
        &GRAPHENE_RECT_INIT(0, AG_TOP, W, AG_BAR));
    for (k = 0; k < a->n; k++)
    {   const TgAgEntry *e = &a->ent[k];
        float rgb[3], f = umax ? (float)((double)e->u / (double)umax) : 0;
        graphene_rect_t r;
        GdkRGBA c;

        tg_soup_color(e->origin, rgb);
        c = (GdkRGBA){ rgb[0], rgb[1], rgb[2], 0.30f + 0.70f * f };
        x = W * (float)e->place / (float)a->size;
        r = GRAPHENE_RECT_INIT(x, AG_TOP, fmaxf(3.0f,   /* visible */
            W * (float)e->size / (float)a->size), AG_BAR);
        gtk_snapshot_append_color(snap, &c, &r);
        if (v->uses[k])         /* used this epoch: a white tick on top */
            gtk_snapshot_append_color(snap, &white, &GRAPHENE_RECT_INIT(
                r.origin.x, AG_TOP, r.size.width, 3));
    }
    /* the shares: each soup's part of the block, filled as far as used */
    for (s = 0, sx = 0; s < a->nsoups; s++)
    {   float rgb[3], ws = W * (float)a->share[s] / (float)a->size,
            wu = W * (float)(a->used[s] < a->share[s] ? a->used[s] :
            a->share[s]) / (float)a->size,
            y = AG_TOP + AG_BAR + AG_GAP;
        GdkRGBA c;

        tg_soup_color(s, rgb);
        c = (GdkRGBA){ rgb[0], rgb[1], rgb[2], 0.25f };
        gtk_snapshot_append_color(snap, &c,
            &GRAPHENE_RECT_INIT(sx, y, fmaxf(0, ws - 1), AG_SHARE));
        c.alpha = 0.9f;
        gtk_snapshot_append_color(snap, &c,
            &GRAPHENE_RECT_INIT(sx, y, fmaxf(0, fminf(wu, ws - 1)), AG_SHARE));
        sx += ws;
    }
}

static gboolean agora_tooltip(GtkWidget *w, int px, int py, gboolean kb,
    GtkTooltip *tip, void *data)
{   TgAgoraView *v = TG_AGORA_VIEW(w);
    const TgAgora *a = &v->a;
    float W = (float)gtk_widget_get_width(w), sx;
    uint32_t k, s, at;
    char *text = nullptr;

    (void)kb;
    (void)data;
    if (!a->size || W < 40 || px < 0 || px >= W)
        return false;
    at = (uint32_t)((float)px / W * (float)a->size);
    if (py >= AG_TOP && py < AG_TOP + AG_BAR)
    {   for (k = 0; k < a->n; k++)  /* as drawn: at least 3 px */
        {   float x0 = W * (float)a->ent[k].place / (float)a->size;

            if (px >= x0 && px < x0 + fmaxf(3.0f, W *
                (float)a->ent[k].size / (float)a->size))
                break;
        }
        if (k < a->n)
        {   const TgAgEntry *e = &a->ent[k];

            text = g_strdup_printf("Entry %u from soup %u, %u instructions "
                "at %u (address %u), since barrier %u\n"
                "Uses by the other soups (decayed): %" G_GUINT64_FORMAT "\n"
                "Uses this epoch, all soups: %u; in the run: %" G_GUINT64_FORMAT,
                e->aid, e->origin, e->size, e->place, a->base + e->place,
                e->epoch, e->u, v->uses[k], v->usesum[k]);
        }
        else
            text = g_strdup_printf("Free, slot %u of %u", at, a->size);
    }
    else if (py >= AG_TOP + AG_BAR + AG_GAP)
        for (s = 0, sx = 0; s < a->nsoups; s++)
        {   sx += W * (float)a->share[s] / (float)a->size;
            if (px < sx)
            {   text = g_strdup_printf("Soup %u: share %u of %u slots, %u "
                    "used; its entries' uses by the others %" G_GUINT64_FORMAT,
                    s, a->share[s], a->size, a->used[s], a->u[s]);
                break;
            }
        }
    if (!text)
        return false;
    gtk_tooltip_set_text(tip, text);
    g_free(text);
    return true;
}

static void agora_clear(TgAgoraView *v)
{   g_free(v->a.ent);
    g_free(v->uses);
    g_free(v->usesum);
    memset(&v->a, 0, sizeof v->a);
    v->uses = nullptr;
    v->usesum = nullptr;
}

static void agora_dispose(GObject *o)
{   agora_clear(TG_AGORA_VIEW(o));
    G_OBJECT_CLASS(tg_agora_view_parent_class)->dispose(o);
}

static void tg_agora_view_class_init(TgAgoraViewClass *c)
{   GTK_WIDGET_CLASS(c)->snapshot = agora_snapshot;
    G_OBJECT_CLASS(c)->dispose = agora_dispose;
}

static void tg_agora_view_init(TgAgoraView *v)
{   gtk_widget_set_size_request(GTK_WIDGET(v), 200,
        (int)(AG_TOP + AG_BAR + AG_GAP + AG_SHARE));
    gtk_widget_set_has_tooltip(GTK_WIDGET(v), true);
    g_signal_connect(v, "query-tooltip", G_CALLBACK(agora_tooltip), nullptr);
    gtk_widget_set_visible(GTK_WIDGET(v), false);
}

GtkWidget *tg_agora_view_new(void)
{   return g_object_new(TG_TYPE_AGORA_VIEW, nullptr);
}

/* every soup holds the same entries (the mirror); their uses differ */
void tg_agora_view_set(TgAgoraView *v, TgModel *const *models, uint32_t n)
{   const TgAgora *first = nullptr;
    uint32_t i, j, k;

    for (i = 0; i < n && !first; i++)
        first = tg_model_view(models[i])->agora;
    agora_clear(v);
    gtk_widget_set_visible(GTK_WIDGET(v), first != nullptr);
    if (!first)
        return;
    v->a = *first;
    v->a.ent = g_memdup2(first->ent, sizeof *first->ent * (first->n ?
        first->n : 1));
    v->uses = g_new0(uint32_t, first->n ? first->n : 1);
    v->usesum = g_new0(uint64_t, first->n ? first->n : 1);
    for (i = 0; i < n; i++)
    {   const TgAgora *g = tg_model_view(models[i])->agora;

        if (!g)
            continue;
        for (k = 0, j = 0; k < first->n; k++)
        {   /* the entries are in the same order in every soup's frame,
             * barring a frame from another epoch: match by aid */
            while (j < g->n && g->ent[j].aid < first->ent[k].aid)
                j++;
            if (j < g->n && g->ent[j].aid == first->ent[k].aid)
            {   v->uses[k] += g->ent[j].uses;
                v->usesum[k] += g->ent[j].usesum;
            }
        }
    }
    gtk_widget_queue_draw(GTK_WIDGET(v));
}

/* ---- sparkline ---- */

struct _TgSpark
{   GtkWidget parent;
    float *y;
    uint32_t n;
};

G_DEFINE_FINAL_TYPE(TgSpark, tg_spark, GTK_TYPE_WIDGET)

static void spark_snapshot(GtkWidget *w, GtkSnapshot *snap)
{   TgSpark *v = TG_SPARK(w);
    float W = (float)gtk_widget_get_width(w),
        H = (float)gtk_widget_get_height(w), lo, hi;
    GskPathBuilder *pb, *fb;
    GskPath *path, *fill;
    GskStroke *st;
    GdkRGBA fg, area;
    uint32_t k;

    if (v->n < 2 || W < 4 || H < 4)
        return;
    lo = hi = v->y[0];
    for (k = 1; k < v->n; k++)
    {   lo = fminf(lo, v->y[k]);
        hi = fmaxf(hi, v->y[k]);
    }
    lo = fminf(lo, 0);                 /* counts: from zero */
    if (hi <= lo)
        hi = lo + 1;
    gtk_widget_get_color(w, &fg);
    area = fg;
    area.alpha = 0.12f;
    fg.alpha = 0.75f;
    pb = gsk_path_builder_new();
    fb = gsk_path_builder_new();
    gsk_path_builder_move_to(fb, 0, H);
    for (k = 0; k < v->n; k++)
    {   float x = W * (float)k / (float)(v->n - 1),
            y = H - 1 - (H - 2) * (v->y[k] - lo) / (hi - lo);

        if (k)
            gsk_path_builder_line_to(pb, x, y);
        else
            gsk_path_builder_move_to(pb, x, y);
        gsk_path_builder_line_to(fb, x, y);
    }
    gsk_path_builder_line_to(fb, W, H);
    gsk_path_builder_close(fb);
    fill = gsk_path_builder_free_to_path(fb);
    gtk_snapshot_append_fill(snap, fill, GSK_FILL_RULE_WINDING, &area);
    path = gsk_path_builder_free_to_path(pb);
    st = gsk_stroke_new(1.25f);
    gtk_snapshot_append_stroke(snap, path, st, &fg);
    gsk_stroke_free(st);
    gsk_path_unref(path);
    gsk_path_unref(fill);
}

static void spark_dispose(GObject *o)
{   TgSpark *v = TG_SPARK(o);

    g_clear_pointer(&v->y, g_free);
    G_OBJECT_CLASS(tg_spark_parent_class)->dispose(o);
}

static void tg_spark_class_init(TgSparkClass *c)
{   G_OBJECT_CLASS(c)->dispose = spark_dispose;
    GTK_WIDGET_CLASS(c)->snapshot = spark_snapshot;
}

static void tg_spark_init(TgSpark *v)
{   gtk_widget_set_hexpand(GTK_WIDGET(v), true);
    gtk_widget_set_size_request(GTK_WIDGET(v), 60, 26);
}

GtkWidget *tg_spark_new(void)
{   return g_object_new(TG_TYPE_SPARK, nullptr);
}

void tg_spark_set(TgSpark *v, const float *y, uint32_t n)
{   g_clear_pointer(&v->y, g_free);
    v->n = n;
    v->y = n ? g_memdup2(y, n * sizeof *y) : nullptr;
    gtk_widget_queue_draw(GTK_WIDGET(v));
}
