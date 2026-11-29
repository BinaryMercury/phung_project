#ifndef __PHUNG_VISUALIZER_H
#define __PHUNG_VISUALIZER_H

#include <glib-object.h>
#include <gtk/gtk.h>

G_BEGIN_DECLS

#define PHUNG_VISUALIZER_TYPE phung_visualizer_get_type()
G_DECLARE_FINAL_TYPE (PhungVisualizer, phung_visualizer, PHUNG, VISUALIZER, GtkDrawingArea)

G_END_DECLS

#include "phung_main_window.h"

G_BEGIN_DECLS

PhungVisualizer *phung_visualizer_new(GdkGLContext *gl_context);

G_END_DECLS

#include "phung_data_source.h"

typedef enum {
    PHUNG_VISUALIZER_RASTERVALUES = 0
} phung_visualizer_id_t;

void phung_visualizer_set_data(PhungVisualizer *visualizer, phung_data_source_t *data);
phung_data_source_t *phung_visualizer_get_data(PhungVisualizer *visualizer);

#endif
