/* views.h - the drawn views of tierra-gui: soup map, population (Phase 5)
 *
 * Part of this Tierra fork (README.md, CHANGES.md) and distributed, like
 * all of it, under the terms of the Tierra license in tierra/license.h.
 */
#ifndef TG_VIEWS_H
#define TG_VIEWS_H

#include <gtk/gtk.h>
#include "model.h"

typedef enum
{   TG_COLOR_GENOTYPE,
    TG_COLOR_SIZE,
    TG_COLOR_TASKS,              /* world W: by credited tasks (EMAP) */
    TG_COLOR_COLONIES,           /* ecology E: by colony (EMAP) */
} TgColorMode;

/* colour of a task mask: grey for none, the hue of the hardest task,
 * brighter with more tasks */
void tg_task_color(uint32_t mask, bool dark, float rgb[3]);

/* colour of a genotype, the same in every view: from its size and label */
void tg_genotype_color(uint32_t size, const char *label, TgColorMode mode,
    uint32_t minsize, uint32_t maxsize, float rgb[3]);

/* the soup map: one square per slot, in a grid of the widget's shape */
#define TG_TYPE_SOUP_VIEW (tg_soup_view_get_type())
G_DECLARE_FINAL_TYPE(TgSoupView, tg_soup_view, TG, SOUP_VIEW, GtkWidget)

GtkWidget *tg_soup_view_new(void);
void tg_soup_view_set(TgSoupView *v, const TgView *view, TgColorMode mode,
    const TgKey *selected);
/* zoom (1: the whole soup) centred on the point fx, fy of the soup map
 * (fractions of its width and height); the wheel and dragging do the same
 * interactively, a double click resets */
void tg_soup_view_set_zoom(TgSoupView *v, float zoom, float fx, float fy);
/* zoomed in far enough to draw opcodes (a slot 8 px or more): the
 * stretch of slots in view, to ask for with tg_model_request_soup */
bool tg_soup_view_window(TgSoupView *v, uint32_t *addr, uint32_t *n);
/* called after each zoom or pan */
void tg_soup_view_on_view(TgSoupView *v, void (*moved)(void *data),
    void *data);
/* the model, for the mnemonics on hover */
void tg_soup_view_set_model(TgSoupView *v, const TgModel *m);
void tg_soup_view_set_ram_model(TgSoupView *v, const TgModel *m);
/* colour of an opcode on the zoomed soup map: templates nop0 dark and
 * nop1 light, the others spread over the hues */
void tg_opcode_color(uint8_t op, float rgb[3]);
/* called with the genotype of a clicked slot */
void tg_soup_view_on_pick(TgSoupView *v,
    void (*pick)(const TgKey *key, void *data), void *data);
/* ecology E: a click on an artifact gives its cell record slot */
void tg_soup_view_on_pick_artifact(TgSoupView *v,
    void (*pick)(uint32_t slot, void *data), void *data);

/* population by size over time: a heatmap, size up, time to the right */
#define TG_TYPE_POP_VIEW (tg_pop_view_get_type())
G_DECLARE_FINAL_TYPE(TgPopView, tg_pop_view, TG, POP_VIEW, GtkWidget)

GtkWidget *tg_pop_view_new(void);
void tg_pop_view_set(TgPopView *v, const TgModel *m, uint64_t now);

/* world W: the share of live cells credited with each task over time, one
 * row per task; tasks outside the rewarded set of the time are dimmed */
#define TG_TYPE_TASK_VIEW (tg_task_view_get_type())
G_DECLARE_FINAL_TYPE(TgTaskView, tg_task_view, TG, TASK_VIEW, GtkWidget)

GtkWidget *tg_task_view_new(void);
void tg_task_view_set(TgTaskView *v, const TgModel *m, uint64_t now);

/* multi-soup: the colour of soup i, the same in every view */
void tg_soup_color(uint32_t i, float rgb[3]);

/* cells of every soup over time, on one axis (multi-soup) */
#define TG_TYPE_LINES_VIEW (tg_lines_view_get_type())
G_DECLARE_FINAL_TYPE(TgLinesView, tg_lines_view, TG, LINES_VIEW, GtkWidget)

GtkWidget *tg_lines_view_new(void);
void tg_lines_view_set(TgLinesView *v, TgModel *const *models, uint32_t n,
    int focus);

/* migrants from soup i (row) to soup j (column) in the last interval */
#define TG_TYPE_MATRIX_VIEW (tg_matrix_view_get_type())
G_DECLARE_FINAL_TYPE(TgMatrixView, tg_matrix_view, TG, MATRIX_VIEW,
    GtkWidget)

GtkWidget *tg_matrix_view_new(void);
void tg_matrix_view_set(TgMatrixView *v, uint32_t n, const double *vals,
    int focus);

/* the agora of a multi-soup run (docs/agora-sketch.md): the block with
 * its entries in their origin soup's colour, brighter the more the other
 * soups use them, and under it each soup's share and the part it fills;
 * hidden without an agora */
#define TG_TYPE_AGORA_VIEW (tg_agora_view_get_type())
G_DECLARE_FINAL_TYPE(TgAgoraView, tg_agora_view, TG, AGORA_VIEW, GtkWidget)

GtkWidget *tg_agora_view_new(void);
void tg_agora_view_set(TgAgoraView *v, TgModel *const *models, uint32_t n);

/* a sparkline: a series of values, the last one at the right */
#define TG_TYPE_SPARK (tg_spark_get_type())
G_DECLARE_FINAL_TYPE(TgSpark, tg_spark, TG, SPARK, GtkWidget)

GtkWidget *tg_spark_new(void);
void tg_spark_set(TgSpark *v, const float *y, uint32_t n);

#endif /* TG_VIEWS_H */
