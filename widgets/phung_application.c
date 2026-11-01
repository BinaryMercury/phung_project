#include <gtk/gtk.h>

#include "phung_application.h"
#include "phung_main_window.h"

static void
quit_activated (GSimpleAction *action,
                GVariant      *parameter,
                gpointer      app) {
    g_application_quit (G_APPLICATION (app));
}

static GActionEntry app_entries[] =
{
    { "quit", quit_activated, NULL, NULL, NULL }
};

struct _PhungApplication
{
    GtkApplication parent;
};

typedef struct _PhungApplicationPrivate PhungApplicationPrivate;

struct _PhungApplicationPrivate
{
    GSettings *settings;
    PhungMainWindow *main_window;
};

G_DEFINE_TYPE_WITH_PRIVATE (PhungApplication, phung_application, GTK_TYPE_APPLICATION)

static void
phung_application_init (PhungApplication *app) {
}

void phung_application_window_removed(GtkApplication *application, GtkWindow *window) {
    PhungApplicationPrivate *priv = phung_application_get_instance_private(PHUNG_APPLICATION(application));
    if (window == GTK_WINDOW(priv->main_window)) {
        priv->main_window = NULL;
    }
    GTK_APPLICATION_CLASS(phung_application_parent_class)->window_removed(application, window);
}

static void
phung_application_activate (GApplication *app) {
    PhungApplicationPrivate *priv = phung_application_get_instance_private(PHUNG_APPLICATION(app));
    priv->settings = g_settings_new("org.cctom.phungpj.settings");
    priv->main_window = phung_main_window_new(PHUNG_APPLICATION(app));
    gtk_application_window_set_show_menubar(GTK_APPLICATION_WINDOW(priv->main_window), FALSE);
    gint32 default_width, default_height;
    g_settings_get(priv->settings, "main-window-size", "(ii)", &default_width, &default_height);
    gtk_window_set_default_size(GTK_WINDOW(priv->main_window), default_width, default_height);
    gtk_window_present(GTK_WINDOW(priv->main_window));
}

static void
phung_application_startup (GApplication *app) {
    GtkBuilder *builder;
    GMenuModel *app_menu;
    const gchar *quit_accels[2] = { "<Ctrl>Q", NULL };

    G_APPLICATION_CLASS (phung_application_parent_class)->startup (app);

    g_action_map_add_action_entries (G_ACTION_MAP (app),
                                     app_entries,
                                     G_N_ELEMENTS (app_entries),
                                     app);
    gtk_application_set_accels_for_action (GTK_APPLICATION (app),
                                           "app.quit",
                                           quit_accels);

    builder = gtk_builder_new_from_resource ("/org/cctom/phungpj/main_window_menu.ui");
    app_menu = G_MENU_MODEL (gtk_builder_get_object (builder, "mainwindowmenu"));
    gtk_application_set_app_menu (GTK_APPLICATION (app), app_menu);
    g_object_unref (builder);

    GtkCssProvider *css_provider = gtk_css_provider_new();
    gtk_css_provider_load_from_resource(css_provider, "/org/cctom/phungpj/main_window.css");
    gtk_style_context_add_provider_for_screen(
        gdk_display_get_default_screen(
            gdk_display_get_default()),
        GTK_STYLE_PROVIDER(css_provider),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
}

static void
phung_application_shutdown (GApplication *app) {
    PhungApplicationPrivate *priv = phung_application_get_instance_private(PHUNG_APPLICATION(app));
    if (priv->main_window != NULL) {
        gint width, height;
        gtk_window_get_size(GTK_WINDOW(priv->main_window), &width, &height);
        g_settings_set(priv->settings, "main-window-size", "(ii)", width, height);
    }
    g_clear_object(&priv->settings);
    G_APPLICATION_CLASS(phung_application_parent_class)->shutdown(app);
}

static void
phung_application_class_init (PhungApplicationClass *class) {
    GApplicationClass *object_class = G_APPLICATION_CLASS (class);
    object_class->activate = phung_application_activate;
    object_class->startup = phung_application_startup;
    object_class->shutdown = phung_application_shutdown;
    GTK_APPLICATION_CLASS(class)->window_removed = phung_application_window_removed;
}

PhungApplication *
phung_application_new (void) {
    return g_object_new (PHUNG_APPLICATION_TYPE,
                         "application-id",
                         "org.cctom.phungpj",
                         "flags",
                         G_APPLICATION_HANDLES_OPEN,
                         NULL);
}
