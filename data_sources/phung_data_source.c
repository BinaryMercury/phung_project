#include "phung_data_source.h"

#include "NetCDF/pds_netcdf_2d_float_array.h"
static void (*cleanup_functions[])(phung_data_source_t *) = {
    [PHUNG_DATA_SOURCE_NETCDF] = pds_netcdf_2d_float_array_cleanup
};

void phung_data_source_cleanup(phung_data_source_t *data_source) {
    cleanup_functions[data_source->id](data_source);
}
