#ifndef _PDS_NETCDF_2D_FLOAT_ARRAY_H
#define _PDS_NETCDF_2D_FLOAT_ARRAY_H

#include <gtk/gtk.h>
#include <stdbool.h>

#include "phung_data_source.h"

bool pds_netcdf_2d_float_array_get_set_control_interface(GtkContainer *container, char **dof_labels);
bool pds_netcdf_2d_float_array_load_data(phung_data_source_t *data_source);
void pds_netcdf_2d_float_array_cleanup(phung_data_source_t *data_source);

#endif
