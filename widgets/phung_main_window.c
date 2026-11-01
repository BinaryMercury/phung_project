#include <gtk/gtk.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>

#include "phung_application.h"
#include "phung_main_window.h"
#include "phung_main_window_paned.h"
#include "phung_select_window.h"
#include "phung_visualizer.h"

struct _PhungMainWindow
{
    GtkApplicationWindow parent;
};

typedef struct _PhungMainWindowPrivate PhungMainWindowPrivate;

struct _PhungMainWindowPrivate
{
    GSettings *settings;
    GtkWidget *main_window_box;
    GtkWidget *select_window;
    GdkGLContext *gl_context;
    GLuint framebuffer;
};

G_DEFINE_TYPE_WITH_PRIVATE (PhungMainWindow, phung_main_window, GTK_TYPE_APPLICATION_WINDOW)

void vsplit_button_clicked_cb(GtkButton *button, PhungMainWindow *main_window) {
    PhungMainWindowPrivate *priv = phung_main_window_get_instance_private(main_window);
    GtkWidget *current_visualizer = gtk_window_get_focus(GTK_WINDOW(main_window));
    if (!PHUNG_IS_VISUALIZER(current_visualizer)) return;
    GtkContainer *current_container = GTK_CONTAINER(gtk_widget_get_parent(GTK_WIDGET(current_visualizer)));
    GtkPaned *new_paned = GTK_PANED(phung_main_window_paned_new(GTK_ORIENTATION_HORIZONTAL));
    gtk_widget_show(GTK_WIDGET(new_paned));
    GtkWidget *new_visualizer = GTK_WIDGET(phung_visualizer_new(priv->gl_context));
    gtk_paned_add2(new_paned, new_visualizer);
    gtk_widget_show(new_visualizer);
    GtkAllocation allocation = { 0 };
    gtk_widget_get_allocation(GTK_WIDGET(current_visualizer), &allocation);
    gtk_paned_set_position(new_paned, allocation.width >> 1);
    g_object_ref(current_visualizer);
    if (GTK_IS_PANED(current_container)) {
        if (gtk_paned_get_child1(GTK_PANED(current_container)) == current_visualizer) {
            gtk_container_remove(current_container, current_visualizer);
            gtk_paned_add1(new_paned, current_visualizer);
            gtk_paned_add1(GTK_PANED(current_container), GTK_WIDGET(new_paned));
        } else {
            gtk_container_remove(current_container, current_visualizer);
            gtk_paned_add1(new_paned, current_visualizer);
            gtk_paned_add2(GTK_PANED(current_container), GTK_WIDGET(new_paned));
        }
    } else {
        gtk_container_remove(current_container, current_visualizer);
        gtk_paned_add1(new_paned, current_visualizer);
        gtk_container_add(current_container, GTK_WIDGET(new_paned));
    }
}

void hsplit_button_clicked_cb(GtkButton *button, PhungMainWindow *main_window) {
    PhungMainWindowPrivate *priv = phung_main_window_get_instance_private(main_window);
    GtkWidget *current_visualizer = gtk_window_get_focus(GTK_WINDOW(main_window));
    if (!PHUNG_IS_VISUALIZER(current_visualizer)) return;
    GtkContainer *current_container = GTK_CONTAINER(gtk_widget_get_parent(current_visualizer));
    GtkPaned *new_paned = GTK_PANED(phung_main_window_paned_new(GTK_ORIENTATION_VERTICAL));
    gtk_widget_show(GTK_WIDGET(new_paned));
    GtkWidget *new_visualizer = GTK_WIDGET(phung_visualizer_new(priv->gl_context));
    gtk_paned_add2(new_paned, new_visualizer);
    gtk_widget_show(new_visualizer);
    GtkAllocation allocation = { 0 };
    gtk_widget_get_allocation(GTK_WIDGET(current_visualizer), &allocation);
    gtk_paned_set_position(new_paned, allocation.height >> 1);
    g_object_ref(current_visualizer);
    if (GTK_IS_PANED(current_container)) {
        if (gtk_paned_get_child1(GTK_PANED(current_container)) == current_visualizer) {
            gtk_container_remove(current_container, current_visualizer);
            gtk_paned_add1(new_paned, current_visualizer);
            gtk_paned_add1(GTK_PANED(current_container), GTK_WIDGET(new_paned));
        } else {
            gtk_container_remove(current_container, current_visualizer);
            gtk_paned_add1(new_paned, current_visualizer);
            gtk_paned_add2(GTK_PANED(current_container), GTK_WIDGET(new_paned));
        }
    } else {
        gtk_container_remove(current_container, current_visualizer);
        gtk_paned_add1(new_paned, current_visualizer);
        gtk_container_add(current_container, GTK_WIDGET(new_paned));
    }
}

void desplit_button_clicked_cb(GtkButton *button, gpointer data) {
    GtkContainer *current_container;
    GtkWidget *current_focus;
    current_focus = gtk_window_get_focus(GTK_WINDOW(data));
    if (current_focus == NULL) return;
    if (GTK_IS_PANED(current_focus)) {
        current_container = GTK_CONTAINER(current_focus);
    } else if (PHUNG_IS_VISUALIZER(current_focus)) {
        current_container = GTK_CONTAINER(gtk_widget_get_parent(current_focus));
    } else {
        return;
    }
    if (GTK_IS_PANED(current_container)) {
        GtkPaned *current_paned = GTK_PANED(current_container);
        GtkWidget *child;
        do {
            gint paned_int_property;
            g_object_get(G_OBJECT(current_container), "min-position", &paned_int_property, NULL);
            if (paned_int_property == gtk_paned_get_position(current_paned)) {
                child = gtk_paned_get_child2(current_paned);
                g_object_ref(child);
                gtk_container_remove(current_container, child);
                gtk_widget_destroy(gtk_paned_get_child1(current_paned));
                break;
            }
            g_object_get(G_OBJECT(current_container), "max-position", &paned_int_property, NULL);
            if (paned_int_property == gtk_paned_get_position(current_paned)) {
                child = gtk_paned_get_child1(current_paned);
                g_object_ref(child);
                gtk_container_remove(current_container, child);
                gtk_widget_destroy(gtk_paned_get_child2(current_paned));
                break;
            }
            return;
        } while(0);
        GtkContainer *parent_container = GTK_CONTAINER(gtk_widget_get_parent(GTK_WIDGET(current_container)));
        if (GTK_IS_PANED(parent_container)) {
            if (gtk_paned_get_child1(GTK_PANED(parent_container)) == GTK_WIDGET(current_container)) {
                gtk_widget_destroy(GTK_WIDGET(current_container));
                gtk_paned_add1(GTK_PANED(parent_container), child);
            } else {
                gtk_widget_destroy(GTK_WIDGET(current_container));
                gtk_paned_add2(GTK_PANED(parent_container), child);
            }
        } else {
            gtk_widget_destroy(GTK_WIDGET(current_container));
            gtk_container_add(parent_container, child);
        }
    }
}

void select_button_clicked_cb(GtkButton *button, gpointer data) {
    GtkWidget *current_focus = gtk_window_get_focus(GTK_WINDOW(data));
    if (current_focus == NULL) return;
    if (!PHUNG_IS_VISUALIZER(current_focus)) return;
    PhungMainWindowPrivate *priv = phung_main_window_get_instance_private(PHUNG_MAIN_WINDOW(data));
    phung_select_window_set_visualizer(PHUNG_VISUALIZER(current_focus));
    phung_select_window_load_visualizer_data(phung_visualizer_get_data(PHUNG_VISUALIZER(current_focus)));
    gtk_widget_show(priv->select_window);
}

gboolean phung_main_window_delete_event_cb(GtkWidget *widget, GdkEventAny *event) {
    PhungMainWindowPrivate *priv = phung_main_window_get_instance_private(PHUNG_MAIN_WINDOW(widget));
    gint width, height;
    gtk_window_get_size(GTK_WINDOW(widget), &width, &height);
    g_settings_set(priv->settings, "main-window-size", "(ii)", width, height);
    if (GTK_WIDGET_CLASS(phung_main_window_parent_class)->delete_event != NULL)
        return GTK_WIDGET_CLASS(phung_main_window_parent_class)->delete_event(widget, event);
    else
        return FALSE;
}

static void
phung_main_window_realize(GtkWidget *widget) {
    GTK_WIDGET_CLASS(phung_main_window_parent_class)->realize(widget);
    PhungMainWindowPrivate *priv = phung_main_window_get_instance_private(PHUNG_MAIN_WINDOW(widget));
    GdkWindow *gdk_window = gtk_widget_get_window(widget);
    GError *error = NULL;
    priv->gl_context = gdk_window_create_gl_context(gdk_window, &error);
    gdk_gl_context_make_current(priv->gl_context);
    glGenFramebuffers(1, &priv->framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, priv->framebuffer);
    GtkWidget *visualizer = GTK_WIDGET(phung_visualizer_new(priv->gl_context));
    gtk_widget_show(visualizer);
    gtk_container_add(GTK_CONTAINER(priv->main_window_box), visualizer);
}

static void
phung_main_window_init (PhungMainWindow *win) {
    gtk_widget_init_template (GTK_WIDGET (win));
    PhungMainWindowPrivate *priv = phung_main_window_get_instance_private(win);
    priv->settings = g_settings_new("org.cctom.phungpj.settings");
    priv->select_window = phung_select_window_init(win);
}

static void
phung_main_window_dispose (GObject *object) {
    PhungMainWindowPrivate *priv = phung_main_window_get_instance_private(PHUNG_MAIN_WINDOW(object));
    g_clear_object(&priv->settings);
    glDeleteFramebuffers(1, &priv->framebuffer);
    G_OBJECT_CLASS(phung_main_window_parent_class)->dispose(object);
}

static void
phung_main_window_class_init (PhungMainWindowClass *class) {
    G_OBJECT_CLASS(class)->dispose = phung_main_window_dispose;
    GTK_WIDGET_CLASS(class)->realize = phung_main_window_realize;
    GTK_WIDGET_CLASS(class)->delete_event = phung_main_window_delete_event_cb;
    gtk_widget_class_set_template_from_resource (GTK_WIDGET_CLASS (class), "/org/cctom/phungpj/main_window.ui");
    gtk_widget_class_bind_template_child_private (GTK_WIDGET_CLASS (class), PhungMainWindow, main_window_box);
}

PhungMainWindow *
phung_main_window_new (PhungApplication *app) {
    return g_object_new (PHUNG_MAIN_WINDOW_TYPE,
                         "application",
                         app,
                         NULL);
}
