#include <netcdf.h>
#include "pds_netcdf_2d_float_array.h"
#include "phung_visualizer_data_interface.h"

typedef struct {
    gchar *source_file;
    int source_variable_id;
    int *selected_dimension_id;
    size_t *selected_dimension_value_idx;
    int *dof_dimension_id;
} pds_netcdf_2d_float_array_control_block_t;

axes_orientation_t axes_orientation_map[2] = {
    AXES_ALIGNED,
    AXES_SWAPPED
};

bool pds_netcdf_2d_float_array_get_set_control_interface(GtkContainer *container, char **dof_labels) {
    return true;
}

bool pds_netcdf_2d_float_array_load_data(phung_data_source_t *data_source) {
    pds_netcdf_2d_float_array_control_block_t *control_block = data_source->control_block;
    data_source->interface_id = PHUNG_2D_FLOAT_ARRAY;

    int netcdf_id;
    size_t dimension_length[2];
    nc_open(control_block->source_file, NC_NOWRITE, &netcdf_id);
    for(int i = 0; i < PHUNG_2D_FLOAT_ARRAY_DOFS; i++) {
        nc_inq_dimlen(netcdf_id, control_block->dof_dimension_id[i], &dimension_length[i]);
    }
    phung_2d_float_array_t *float_array = malloc(sizeof(phung_2d_float_array_t) + sizeof(float) * dimension_length[0] * dimension_length[1]);
    float_array->orientation = -1;
    data_source->data = float_array;

    int variable_dimension_count = 0;
    int variable_type = 0;
    nc_inq_varndims(netcdf_id, control_block->source_variable_id, &variable_dimension_count);
    nc_inq_vartype(netcdf_id, control_block->source_variable_id, &variable_type);
    size_t *data_read_start_index = calloc(variable_dimension_count, sizeof(size_t));
    size_t *data_read_length = calloc(variable_dimension_count, sizeof(size_t));
    int *variable_dimension_id = malloc(sizeof(int) * variable_dimension_count);
    nc_inq_vardimid(netcdf_id, control_block->source_variable_id, variable_dimension_id);
    for(int i = 0; i < variable_dimension_count; i++) {
        for(int j = 0; j < variable_dimension_count - PHUNG_2D_FLOAT_ARRAY_DOFS; j++) {
            if (variable_dimension_id[i] == control_block->selected_dimension_id[j]) {
                data_read_start_index[i] = control_block->selected_dimension_value_idx[j];
                data_read_length[i] = 1;
            }
        }
        for(int j = 0; j < PHUNG_2D_FLOAT_ARRAY_DOFS; j++) {
            if (variable_dimension_id[i] == control_block->dof_dimension_id[j]) {
                if (float_array->orientation == -1) {
                    float_array->orientation = axes_orientation_map[j];
                }
                data_read_start_index[i] = 0;
                data_read_length[i] = dimension_length[j];
            }
        }
    }
    free(variable_dimension_id);
    if (float_array->orientation == AXES_ALIGNED) {
        float_array->axis_size[0] = dimension_length[0];
        float_array->axis_size[1] = dimension_length[1];
    } else {
        float_array->axis_size[0] = dimension_length[1];
        float_array->axis_size[1] = dimension_length[0];
    }

    double *double_data = NULL;
    switch(variable_type) {
        case NC_FLOAT:
            nc_get_vara_float(netcdf_id, control_block->source_variable_id, data_read_start_index, data_read_length, float_array->data);
            break;
        case NC_DOUBLE:
            double_data = malloc(sizeof(double) * dimension_length[0] * dimension_length[1]);
            nc_get_vara_double(netcdf_id, control_block->source_variable_id, data_read_start_index, data_read_length, double_data);
            for(int i = 0; i < dimension_length[0] * dimension_length[1]; i++) {
                float_array->data[i] = (float)double_data[i];
            }
            free(double_data);
            break;
        default:
            return false;
    }
    free(data_read_start_index);
    free(data_read_length);
    nc_close(netcdf_id);
    return true;
}

void pds_netcdf_2d_float_array_cleanup(phung_data_source_t *data_source) {
    if (data_source->control_block == NULL) return;
    pds_netcdf_2d_float_array_control_block_t *control_block = data_source->control_block;
    free(control_block->source_file);
    free(control_block->selected_dimension_id);
    free(control_block->selected_dimension_value_idx);
    free(control_block->dof_dimension_id);
    data_source->control_block = NULL;
}
