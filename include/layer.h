#ifndef LAYER_H
#define LAYER_H
/* The layers of the 3D picture. */

#include "types.h"

enum { LAYERS = 12, LAYER_LIST_END = 0x1000000 };

typedef struct {
    s32 unused0 : 22, number : 2, unused24 : 2, hidden : 1, priority : 2, option : 1, unused30 : 2;
} LayerMode;

/* The mode of a node. */
enum { NODE_WITH_MATRIX = 2, NODE_AT_POSITION = 0x10, NODE_WITH_POSITION = 0x12 };

/* The address of the color table has 24 bits in three parts. A radius is a float without its low 16 bits. */
typedef struct {
    u32 serial : 22, mode : 10;
    u32 scale;
    u32 texture_offset;
    u32 color_low : 13, lod : 7, matrix : 12;
    f32 x, y, z;
    u32 color_middle : 4, child : 28;
    u32 color_high : 7, next : 25;
    u16 blend_radius, cull_radius;
} Node;

/* One layer, in the form that the 3D hardware reads. The last four members are only for the program. */
typedef struct {
    LayerMode mode;
    s32 next;
    s32 root;
    f32 detail;
    f32 sun_z, sun_x, sun_y, sun_intensity;
    f32 scale_x, scale_y, offset_y, offset_x;
    f32 plane[4][2];
    u16 height, width;
    s32 unused54;
    s32 matrix_base, detail_table;
    s32 unused60, unused64;
    u16 top, left;
    LayerMode mode2;
    u16 sight_y, sight_x;
    u16 spot_height, spot_y, spot_width, spot_x;
    f32 spot_range;
    u32 : 18, spot_color : 3, spot_fog_color : 3, scroll_fog : 8;
    f32 spot_start;
    u8 unused88, fog_red, fog_green, fog_blue;
    f32 fog_density;
    u8 unused90, fog_attenuation, ambient, scroll_attenuation;
    u16 fog_ambient, fog_start;
    f32 matrix[4][5];
    Node node;
    s32 list_start, list_used, list_end;
    f32 scroll_distance;
} Layer;

extern Layer layers[];
extern Layer *layer_current;
extern s32 layer_number, layer_total;

extern s32 layer_extra;
extern s32 layer_flash;
extern s32 layer_mark;

extern s32 layer_create();
extern s32 layer_select();
#define SELECT_LAYER(layer) \
    if (model_limit) \
        layer_select(layer)

extern void layer_set_mode(s32 priority, s32 number, s32 option, s32 hidden);
extern void layer_set_sun(f32 x, f32 y, f32 z, f32 intensity, s32 ambient);
extern void layer_set_view(f32 x0, f32 y0, f32 x1, f32 y1, f32 left, f32 right, f32 top, f32 bottom);
extern Layer *layer_get(void);

/* The game can run without the 3D picture. */
#define SELECT_LAYER(layer) \
    if (model_limit) \
        layer_select(layer)
#endif
