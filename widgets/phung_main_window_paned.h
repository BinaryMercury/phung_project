#ifndef __PHUNG_MAIN_WINDOW_PANED_H
#define __PHUNG_MAIN_WINDOW_PANED_H

#include <glib-object.h>
#include <gtk/gtk.h>

G_BEGIN_DECLS

#define PHUNG_MAIN_WINDOW_PANED_TYPE phung_main_window_paned_get_type()
G_DECLARE_FINAL_TYPE (PhungMainWindowPaned, phung_main_window_paned, PHUNG, MAIN_WINDOW_PANED, GtkPaned)

PhungMainWindowPaned *phung_main_window_paned_new (GtkOrientation orientation);

G_END_DECLS

#endif
