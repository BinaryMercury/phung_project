#ifndef __PHUNG_APPLICATION_H
#define __PHUNG_APPLICATION_H

#include <glib-object.h>
#include <gtk/gtk.h>

G_BEGIN_DECLS

#define PHUNG_APPLICATION_TYPE phung_application_get_type()
G_DECLARE_FINAL_TYPE (PhungApplication, phung_application, PHUNG, APPLICATION, GtkApplication)

PhungApplication *phung_application_new(void);

G_END_DECLS

#endif
