#include <gtk/gtk.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>

#include "phung_visualizer.h"
#include "phung_visualizer_data_interface.h"

struct _PhungVisualizer
{
    GtkDrawingArea parent;
};

typedef struct _PhungVisualizerPrivate PhungVisualizerPrivate;

struct _PhungVisualizerPrivate
{
    phung_visualizer_id_t id;

    GdkGLContext *gl_context;

    phung_data_source_t *data;

    int window_x;
    int window_y;
    int allocation_width;
    int allocation_height;
    int viewport_size;
    GLfloat position[2];
    GLfloat scale[2];

    GLuint texture_name;
    GLuint texture_coordinate_buffer;
    GLuint renderbuffer_name;

    float ignored_value;
};

G_DEFINE_TYPE_WITH_PRIVATE (PhungVisualizer, phung_visualizer, GTK_TYPE_DRAWING_AREA)

static GLuint g_vertex_array[2] = { 0 };
static GLuint g_buffer[3] = { 0 };

static int g_rastervalues_count = 0;
static GLuint g_rastervalues_program = 0;
static GLuint g_rastervalues_vertex_shader = 0;
static GLuint g_rastervalues_fragment_shader = 0;

static void rastervalues_init(void) {
    glEnable(GL_TEXTURE_2D);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);

    GBytes *source = g_resources_lookup_data("/org/cctom/phungpj/rastervalues_vertex_shader.glsl", G_RESOURCE_LOOKUP_FLAGS_NONE, NULL);
    gsize source_size;
    const char *sources[1];
    int source_lengths[1];
    sources[0] = g_bytes_get_data(source, &source_size);
    source_lengths[0] = source_size;
    g_rastervalues_vertex_shader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(g_rastervalues_vertex_shader, 1, sources, source_lengths);
    glCompileShader(g_rastervalues_vertex_shader);
    g_bytes_unref(source);
    source = g_resources_lookup_data("/org/cctom/phungpj/rastervalues_fragment_shader.glsl", G_RESOURCE_LOOKUP_FLAGS_NONE, NULL);
    sources[0] = g_bytes_get_data(source, &source_size);
    source_lengths[0] = source_size;
    g_rastervalues_fragment_shader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(g_rastervalues_fragment_shader, 1, sources, source_lengths);
    glCompileShader(g_rastervalues_fragment_shader);
    g_bytes_unref(source);
    glReleaseShaderCompiler();
    g_rastervalues_program = glCreateProgram();
    glAttachShader(g_rastervalues_program, g_rastervalues_vertex_shader);
    glAttachShader(g_rastervalues_program, g_rastervalues_fragment_shader);
    glLinkProgram(g_rastervalues_program);

    glGenVertexArrays(2, g_vertex_array);
    glGenBuffers(3, g_buffer);
    GLfloat verticies[4][2] = {
        { 1.0, 0.0 },
        { 0.0, 0.0 },
        { 1.0, 1.0 },
        { 0.0, 1.0 }
    };
    glBindBuffer(GL_ARRAY_BUFFER, g_buffer[0]);
    glBufferStorage(GL_ARRAY_BUFFER, sizeof(verticies), verticies, 0);
    glBindVertexArray(g_vertex_array[0]);
    glVertexAttribFormat(0, 2, GL_FLOAT, GL_FALSE, 0);
    glBindVertexBuffer(0, g_buffer[0], 0, sizeof(verticies[0]));
    glEnableVertexAttribArray(0);
    GLfloat texcoords[2][4][2] = {
        {
            { 1.0, 1.0 },
            { 0.0, 1.0 },
            { 1.0, 0.0 },
            { 0.0, 0.0 }
        },
        {
            { 0.0, 0.0 },
            { 0.0, 1.0 },
            { 1.0, 0.0 },
            { 1.0, 1.0 }
        }
    };
    glBindBuffer(GL_ARRAY_BUFFER, g_buffer[1]);
    glBufferStorage(GL_ARRAY_BUFFER, sizeof(texcoords[0]), texcoords[0], 0);
    glVertexAttribFormat(1, 2, GL_FLOAT, GL_FALSE, 0);
    glBindVertexBuffer(1, g_buffer[1], 0, sizeof(texcoords[0][0]));
    glEnableVertexAttribArray(1);
    glBindBuffer(GL_ARRAY_BUFFER, g_buffer[2]);
    glBufferStorage(GL_ARRAY_BUFFER, sizeof(texcoords[1]), texcoords[1], 0);
    glBindVertexBuffer(2, g_buffer[2], 0, sizeof(texcoords[1][0]));
}

static void rastervalues_deinit(void) {
    glDeleteShader(g_rastervalues_vertex_shader);
    glDeleteShader(g_rastervalues_fragment_shader);
    glDeleteProgram(g_rastervalues_program);
    glDeleteVertexArrays(2, g_vertex_array);
    glDeleteBuffers(3, g_buffer);
}

#define REDRAW(priv) do {\
    glUseProgram(g_rastervalues_program);\
    glVertexAttribBinding(0, 0);\
    glVertexAttribBinding(1, (priv)->texture_coordinate_buffer);\
    glVertexAttrib2fv(2, (priv)->position);\
    glVertexAttrib2fv(3, (priv)->scale);\
    glUniform1i(0, 0);\
\
    glViewport(0, 0, (priv)->viewport_size, (priv)->viewport_size);\
    glBindRenderbuffer(GL_RENDERBUFFER, (priv)->renderbuffer_name);\
    glFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, (priv)->renderbuffer_name);\
    glClearColor(0.25, 0.25, 0.25, 0.0);\
    glClear(GL_COLOR_BUFFER_BIT);\
\
    if ((priv)->texture_name == -1) break;\
    glBindTexture(GL_TEXTURE_2D, (priv)->texture_name);\
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);\
} while(0);

void phung_visualizer_realize(GtkWidget *widget) {
    GTK_WIDGET_CLASS(phung_visualizer_parent_class)->realize(widget);
    PhungVisualizerPrivate *priv = phung_visualizer_get_instance_private(PHUNG_VISUALIZER(widget));

    GdkWindow *gdk_window = gtk_widget_get_window(widget);
    gint x, y;
    gdk_window_get_origin(gdk_window, &x, &y);
    priv->window_x = x;
    priv->window_y = y;
}

void phung_visualizer_size_allocate(GtkWidget *widget, GtkAllocation *allocation) {
    GTK_WIDGET_CLASS(phung_visualizer_parent_class)->size_allocate(widget, allocation);
    PhungVisualizerPrivate *priv = phung_visualizer_get_instance_private(PHUNG_VISUALIZER(widget));

    gdk_gl_context_make_current(priv->gl_context);
    glBindRenderbuffer(GL_RENDERBUFFER, priv->renderbuffer_name);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_RGB16F, allocation->width, allocation->height);

    GdkWindow *gdk_window = gtk_widget_get_window(widget);
    gint x, y;
    if (gdk_window != NULL) gdk_window_get_origin(gdk_window, &x, &y);
    if (priv->viewport_size == -1) {
        priv->allocation_width = allocation->width;
        priv->allocation_height = allocation->height;
        priv->viewport_size = allocation->width > allocation->height ? allocation->width : allocation->height;
        return;
    }
    if ((priv->window_x != x) && (priv->window_x + priv->allocation_width != x + allocation->width)) {
        priv->window_x = x;
        priv->window_y = y;
    }
    if (allocation->width > allocation->height) {
        priv->position[0] = (((priv->position[0] + 1.0F)/2.0F * priv->viewport_size + priv->window_x - x)/(float)allocation->width)*2.0F - 1.0F;
        priv->position[1] = -((-(priv->position[1] + 1.0F)/2.0F * priv->viewport_size + priv->window_y + priv->allocation_height - y - allocation->height)/(float)allocation->width)*2.0F - 1.0F;
        priv->scale[0] *= (float)priv->viewport_size/allocation->width;
        priv->scale[1] *= (float)priv->viewport_size/allocation->width;
        priv->viewport_size = allocation->width;
    } else {
        priv->position[0] = (((priv->position[0] + 1.0F)/2.0F * priv->viewport_size + priv->window_x - x)/(float)allocation->height)*2.0F - 1.0F;
        priv->position[1] = -((-(priv->position[1] + 1.0F)/2.0F * priv->viewport_size + priv->window_y + priv->allocation_height - y - allocation->height)/(float)allocation->height)*2.0F - 1.0F;
        priv->scale[0] *= (float)priv->viewport_size/allocation->height;
        priv->scale[1] *= (float)priv->viewport_size/allocation->height;
        priv->viewport_size = allocation->height;
    }
    priv->window_x = x;
    priv->window_y = y;
    priv->allocation_width = allocation->width;
    priv->allocation_height = allocation->height;

    REDRAW(priv);
    glFinish();
}

gboolean phung_visualizer_draw(GtkWidget *widget, cairo_t *cr) {
    PhungVisualizerPrivate *priv = phung_visualizer_get_instance_private(PHUNG_VISUALIZER(widget));

    gdk_cairo_draw_from_gl(cr, gtk_widget_get_window(widget), priv->renderbuffer_name, GL_RENDERBUFFER, 1, 0, 0, priv->allocation_width, priv->allocation_height);
    return TRUE;
}

typedef struct {
    gdouble x, y;
} pan_state_t;

pan_state_t g_pan_state = { 0 };

gboolean phung_visualizer_button_press(GtkWidget *widget, GdkEventButton *event) {
    PhungVisualizer *self = PHUNG_VISUALIZER(widget);
    PhungVisualizerPrivate *priv = phung_visualizer_get_instance_private(self);

    gtk_widget_grab_focus(widget);
    g_pan_state.x = event->x;
    g_pan_state.y = event->y;
    return TRUE;
}

gboolean phung_visualizer_motion_notify(GtkWidget *widget, GdkEventMotion *event) {
    PhungVisualizer *self = PHUNG_VISUALIZER(widget);
    PhungVisualizerPrivate *priv = phung_visualizer_get_instance_private(self);

    priv->position[0] += (priv->scale[0] < 2.0) ? (event->x - g_pan_state.x) * 0.02 / 2.0 : (event->x - g_pan_state.x) * 0.02 / priv->scale[0];
    priv->position[1] -= (priv->scale[0] < 2.0) ? (event->y - g_pan_state.y) * 0.02 / 2.0 : (event->y - g_pan_state.y) * 0.02 / priv->scale[0];
    g_pan_state.x = event->x;
    g_pan_state.y = event->y;

    gdk_gl_context_make_current(priv->gl_context);
    REDRAW(priv);
    glFinish();
    gtk_widget_queue_draw(widget);
    return TRUE;
}

gboolean phung_visualizer_scroll(GtkWidget *widget, GdkEventScroll *event) {
    PhungVisualizer *self = PHUNG_VISUALIZER(widget);
    PhungVisualizerPrivate *priv = phung_visualizer_get_instance_private(self);

    switch(event->direction) {
        case GDK_SCROLL_UP:
            priv->position[0] *= 1.05;
            priv->position[1] *= 1.05;
            priv->scale[0] *= 1.05;
            priv->scale[1] *= 1.05;
            break;
        case GDK_SCROLL_DOWN:
            priv->position[0] /= 1.05;
            priv->position[1] /= 1.05;
            priv->scale[0] /= 1.05;
            priv->scale[1] /= 1.05;
            break;
        default:
            return FALSE;
            break;
    }

    gdk_gl_context_make_current(priv->gl_context);
    REDRAW(priv);
    glFinish();
    gtk_widget_queue_draw(widget);
    return TRUE;
}

static void
phung_visualizer_init (PhungVisualizer *vis) {
    if (g_rastervalues_count == 0) {
        rastervalues_init();
    }
    g_rastervalues_count++;

    gtk_widget_add_events(GTK_WIDGET(vis), GDK_SCROLL_MASK | GDK_BUTTON_PRESS_MASK | GDK_BUTTON1_MOTION_MASK);
    gtk_widget_set_hexpand(GTK_WIDGET(vis), TRUE);
    gtk_widget_set_vexpand(GTK_WIDGET(vis), TRUE);
    gtk_widget_set_can_focus(GTK_WIDGET(vis), TRUE);

    PhungVisualizerPrivate *priv = phung_visualizer_get_instance_private(vis);
    priv->id = PHUNG_VISUALIZER_RASTERVALUES;
    priv->texture_name = -1;
    priv->texture_coordinate_buffer = -1;
    priv->data = NULL;
    priv->window_x = -1;
    priv->window_y = -1;
    priv->allocation_width = -1;
    priv->allocation_height = -1;
    priv->viewport_size = -1;
    priv->position[0] = -0.8;
    priv->position[1] = -0.8;
    priv->scale[0] = 1.6;
    priv->scale[1] = 1.6;
    glGenRenderbuffers(1, &priv->renderbuffer_name);

    priv->ignored_value = -3.402823466e+38F;
}

static void phung_visualizer_finalize(GObject *object) {
    PhungVisualizerPrivate *priv = phung_visualizer_get_instance_private(PHUNG_VISUALIZER(object));

    glDeleteRenderbuffers(1, &priv->renderbuffer_name);
    glDeleteTextures(1, &priv->texture_name);
    if (priv->data != NULL) {
        phung_data_source_cleanup(priv->data);
        free(priv->data);
        priv->data = NULL;
    }

    g_rastervalues_count--;
    if (g_rastervalues_count == 0) {
        rastervalues_deinit();
    }

    G_OBJECT_CLASS(phung_visualizer_parent_class)->finalize(object);
}

typedef enum
{
    PROP_GL_CONTEXT = 1,
    N_PROPERTIES
} PhungVisualizerProperty;

static GParamSpec *obj_properties[N_PROPERTIES] = { NULL };

static void
phung_visualizer_set_property (GObject      *object,
                              guint         property_id,
                              const GValue *value,
                              GParamSpec   *pspec)
{
    PhungVisualizer *self = PHUNG_VISUALIZER (object);
    PhungVisualizerPrivate *priv = phung_visualizer_get_instance_private(self);

    switch ((PhungVisualizerProperty) property_id)
        {
            case PROP_GL_CONTEXT:
                priv->gl_context = g_value_get_pointer (value);
                break;
            default:
                G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
                break;
        }
}

static void
phung_visualizer_get_property (GObject    *object,
                              guint       property_id,
                              GValue     *value,
                              GParamSpec *pspec)
{
    PhungVisualizer *self = PHUNG_VISUALIZER (object);
    PhungVisualizerPrivate *priv = phung_visualizer_get_instance_private(self);

    switch ((PhungVisualizerProperty) property_id)
        {
            case PROP_GL_CONTEXT:
                g_value_set_pointer (value, priv->gl_context);
                break;
            default:
                G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
                break;
        }
}

static void
phung_visualizer_class_init (PhungVisualizerClass *class) {
    GObjectClass *object_class = G_OBJECT_CLASS (class);

    object_class->finalize = phung_visualizer_finalize;
    object_class->set_property = phung_visualizer_set_property;
    object_class->get_property = phung_visualizer_get_property;
    GTK_WIDGET_CLASS(class)->draw = phung_visualizer_draw;
    GTK_WIDGET_CLASS(class)->realize = phung_visualizer_realize;
    GTK_WIDGET_CLASS(class)->size_allocate = phung_visualizer_size_allocate;
    GTK_WIDGET_CLASS(class)->button_press_event = phung_visualizer_button_press;
    GTK_WIDGET_CLASS(class)->motion_notify_event = phung_visualizer_motion_notify;
    GTK_WIDGET_CLASS(class)->scroll_event = phung_visualizer_scroll;

    obj_properties[PROP_GL_CONTEXT] =
        g_param_spec_pointer("gl_context",
                             "GLContext",
                             "GL context",
                             G_PARAM_CONSTRUCT_ONLY | G_PARAM_READWRITE);
    g_object_class_install_properties (object_class, N_PROPERTIES, obj_properties);
}

PhungVisualizer *
phung_visualizer_new (GdkGLContext *gl_context) {
    return g_object_new (PHUNG_VISUALIZER_TYPE,
                         "gl_context",
                         gl_context,
                         NULL);
}

void phung_visualizer_set_data(PhungVisualizer *visualizer, phung_data_source_t *data_source) {
    PhungVisualizerPrivate *priv = phung_visualizer_get_instance_private(visualizer);
    priv->data = data_source;
    phung_2d_float_array_t *float_array = data_source->data;

    gdk_gl_context_make_current(priv->gl_context);

    int texture_width;
    int texture_height;
    for(texture_width = 1; texture_width < float_array->axis_size[1]; texture_width <<= 1) ;
    for(texture_height = 1; texture_height < float_array->axis_size[0]; texture_height <<= 1) ;

    float texture_data[texture_height][texture_width][3];
    memset(texture_data, 0, sizeof(texture_data));
    float min_value = priv->ignored_value;
    float max_value = priv->ignored_value;
    for(int i = 0; i < float_array->axis_size[0] * float_array->axis_size[1]; i++) {
        if (float_array->data[i] != priv->ignored_value) {
            if ((float_array->data[i] < min_value) || (min_value == priv->ignored_value))
                min_value = float_array->data[i];
            if ((float_array->data[i] > max_value) || (max_value == priv->ignored_value))
                max_value = float_array->data[i];
        }
    }

    float (*source_data_array)[float_array->axis_size[0]][float_array->axis_size[1]] = (float (*)[float_array->axis_size[0]][float_array->axis_size[1]])float_array->data;
    for(int v = 0; v < float_array->axis_size[0]; v++) {
        for(int u = 0; u < float_array->axis_size[1]; u++) {
            float clr_scale = (max_value - min_value) / 5.0;
            if ((*source_data_array)[v][u] == priv->ignored_value) {
                texture_data[v][u][0] = 0;
                texture_data[v][u][1] = 0;
                texture_data[v][u][2] = 0;
            } else {
                float datval_clr = ((*source_data_array)[v][u] - min_value) / clr_scale;
                switch((int)datval_clr) {
                    case 0:
                        texture_data[v][u][0] = 1.0;
                        texture_data[v][u][1] = 1.0 * datval_clr;
                        texture_data[v][u][2] = 0;
                        break;
                    case 1:
                        texture_data[v][u][0] = 1.0 - 1.0 * (datval_clr - 1.0);
                        texture_data[v][u][1] = 1.0;
                        texture_data[v][u][2] = 0;
                        break;
                    case 2:
                        texture_data[v][u][0] = 0;
                        texture_data[v][u][1] = 1.0;
                        texture_data[v][u][2] = 1.0 * (datval_clr - 2.0);
                        break;
                    case 3:
                        texture_data[v][u][0] = 0;
                        texture_data[v][u][1] = 1.0 - 1.0 * (datval_clr - 3.0);
                        texture_data[v][u][2] = 1.0;
                        break;
                    case 4:
                        texture_data[v][u][0] = 1.0 * (datval_clr - 4.0);
                        texture_data[v][u][1] = 0;
                        texture_data[v][u][2] = 1.0;
                        break;
                    default:
                        if (datval_clr < 0) {
                            texture_data[v][u][0] = 1.0/8.0;
                            texture_data[v][u][1] = 0;
                            texture_data[v][u][2] = 0;
                        } else if (datval_clr > 5) {
                            texture_data[v][u][0] = 1.0/8.0;
                            texture_data[v][u][1] = 0;
                            texture_data[v][u][2] = 1.0/8.0;
                        } else {
                            texture_data[v][u][0] = 1.0;
                            texture_data[v][u][1] = 0;
                            texture_data[v][u][2] = 1.0;
                        }
                        break;
                }
            }
        }
    }

    glActiveTexture(GL_TEXTURE0);
    glGenTextures(1, &priv->texture_name);
    glBindTexture(GL_TEXTURE_2D, priv->texture_name);
    if (float_array->orientation == AXES_ALIGNED) {
        priv->texture_coordinate_buffer = 1;
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, texture_width, texture_height, 0, GL_RGB, GL_FLOAT, texture_data);
        priv->scale[0] = 2.0*texture_width/float_array->axis_size[1];
        priv->scale[1] = priv->scale[0]*float_array->axis_size[0]/float_array->axis_size[1];
        priv->position[0] = -priv->scale[0]/2;
        priv->position[1] = -priv->scale[1]/2;
    } else {
        priv->texture_coordinate_buffer = 2;
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, texture_width, texture_height, 0, GL_RGB, GL_FLOAT, texture_data);
        priv->scale[1] = 2.0*texture_width/float_array->axis_size[1];
        priv->scale[0] = priv->scale[1]*float_array->axis_size[0]/float_array->axis_size[1];
        priv->position[1] = -priv->scale[0]/2;
        priv->position[0] = -priv->scale[1]/2;
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    REDRAW(priv);
    glFinish();

    free(data_source->data);
}

phung_data_source_t *phung_visualizer_get_data(PhungVisualizer *visualizer) {
    PhungVisualizerPrivate *priv = phung_visualizer_get_instance_private(visualizer);

    return priv->data;
}
