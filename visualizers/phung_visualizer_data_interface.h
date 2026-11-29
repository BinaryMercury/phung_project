#ifndef _PHUNG_VISUALIZER_DATA_INTERFACE_H
#define _PHUNG_VISUALIZER_DATA_INTERFACE_H

typedef enum {
    AXES_ALIGNED = 0,
    AXES_SWAPPED
} axes_orientation_t;

typedef enum {
    PHUNG_2D_FLOAT_ARRAY = 0
} phung_visualizer_data_interface_t;

#define PHUNG_2D_FLOAT_ARRAY_DOFS 2

typedef struct _phung_2d_float_array {
    axes_orientation_t orientation;
    unsigned int axis_size[2];
    float data[];
} phung_2d_float_array_t;

#endif
