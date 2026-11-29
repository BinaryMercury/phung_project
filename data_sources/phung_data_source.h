#ifndef _PHUNG_DATA_SOURCE_H
#define _PHUNG_DATA_SOURCE_H

#include "phung_visualizer_data_interface.h"

typedef enum {
    PHUNG_DATA_SOURCE_NETCDF = 0
} phung_data_source_id_t;

typedef struct _phung_data_source {
    phung_data_source_id_t id;
    void *control_block;
    phung_visualizer_data_interface_t interface_id;
    void *data;
} phung_data_source_t;

void phung_data_source_cleanup(phung_data_source_t *data_source);

#endif
