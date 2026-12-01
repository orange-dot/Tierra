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
} TgColorMode;

/* colour of a genotype, the same in every view: from its size and label */
void tg_genotype_color(uint32_t size, const char *label, TgColorMode mode,
    uint32_t minsize, uint32_t maxsize, float rgb[3]);

/* the soup map: one square per slot, in a grid of the widget's shape */
#define TG_TYPE_SOUP_VIEW (tg_soup_view_get_type())
G_DECLARE_FINAL_TYPE(TgSoupView, tg_soup_view, TG, SOUP_VIEW, GtkWidget)

GtkWidget *tg_soup_view_new(void);
void tg_soup_view_set(TgSoupView *v, const TgView *view, TgColorMode mode,
    const TgKey *selected);
/* called with the genotype of a clicked slot */
void tg_soup_view_on_pick(TgSoupView *v,
    void (*pick)(const TgKey *key, void *data), void *data);

/* population by size over time: a heatmap, size up, time to the right */
#define TG_TYPE_POP_VIEW (tg_pop_view_get_type())
G_DECLARE_FINAL_TYPE(TgPopView, tg_pop_view, TG, POP_VIEW, GtkWidget)

GtkWidget *tg_pop_view_new(void);
void tg_pop_view_set(TgPopView *v, const TgModel *m, uint64_t now);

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

/* a sparkline: a series of values, the last one at the right */
#define TG_TYPE_SPARK (tg_spark_get_type())
G_DECLARE_FINAL_TYPE(TgSpark, tg_spark, TG, SPARK, GtkWidget)

GtkWidget *tg_spark_new(void);
void tg_spark_set(TgSpark *v, const float *y, uint32_t n);

#endif /* TG_VIEWS_H */
