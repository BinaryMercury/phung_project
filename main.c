#include <gtk/gtk.h>

#include "phung_application.h"

int main(int argc, char **argv) {
    return g_application_run(G_APPLICATION(phung_application_new()), argc, argv);
}
