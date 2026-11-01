#include <gtk/gtk.h>

#include "phung_main_window_paned.h"

struct _PhungMainWindowPaned
{
    GtkPaned parent;
};

G_DEFINE_TYPE (PhungMainWindowPaned, phung_main_window_paned, GTK_TYPE_PANED)

gboolean phung_main_window_paned_button_press(GtkWidget *widget, GdkEventButton *event) {
    GTK_WIDGET_CLASS(phung_main_window_paned_parent_class)->button_press_event(widget, event);
    gtk_widget_grab_focus(widget);
    return TRUE;
}

static void
phung_main_window_paned_init (PhungMainWindowPaned *main_window_paned) {
    gtk_widget_set_can_focus(GTK_WIDGET(main_window_paned), TRUE);
}

static void
phung_main_window_paned_class_init (PhungMainWindowPanedClass *class) {
    GObjectClass *object_class = G_OBJECT_CLASS (class);

    GTK_WIDGET_CLASS(class)->button_press_event = phung_main_window_paned_button_press;
}

PhungMainWindowPaned *
phung_main_window_paned_new (GtkOrientation orientation) {
    return g_object_new (PHUNG_MAIN_WINDOW_PANED_TYPE,
                         "orientation",
                         orientation,
                         NULL);
}
