#ifndef __PHUNG_MAIN_WINDOW_H
#define __PHUNG_MAIN_WINDOW_H

#include <glib-object.h>
#include <gtk/gtk.h>

#include "phung_application.h"

G_BEGIN_DECLS

#define PHUNG_MAIN_WINDOW_TYPE phung_main_window_get_type()
G_DECLARE_FINAL_TYPE (PhungMainWindow, phung_main_window, PHUNG, MAIN_WINDOW, GtkApplicationWindow)

PhungMainWindow *phung_main_window_new(PhungApplication *app);

G_END_DECLS

#endif
