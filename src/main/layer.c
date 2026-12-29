#include "layer.h"
#include "fast_sqrt.h"
#include "render.h"

enum { ROOT_MODE = 0x15, LIST_ITEMS = 2048 };

Matrix layer_world_matrix = {
    { 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, -1.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
};
Matrix layer_unit_matrix = {
    { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f },
};

s32 layers_init(void)
{
    s32 i;
    Layer *layer;
    s32 matrix;

    for (i = 0; i < LAYERS; i++) {
        layer = &layers[i];
        layer->mode.unused0 = 0;
        layer->mode.number = i;
        layer->mode.unused24 = 0;
        layer->mode.hidden = 0;
        layer->mode.priority = 0;
        layer->mode.option = 0;
        layer->mode.unused30 = 0;

        layer->next = LAYER_LIST_END;
        layer->root = (i * LAYER_WORDS + VIEW_WORDS) | LAYER_WORD(0);
        layer->detail = 493.77292f;
        layer->sun_z = 0.0f;
        layer->sun_x = 1.0f;
        layer->sun_y = 0.0f;
        layer->sun_intensity = 1.0f;
        layer->scale_x = 1.421806f;
        layer->scale_y = 1.866024f;
        layer->offset_y = layer->offset_x = 0.5f;

        layer->plane[0][0] = 0.33175f;
        layer->plane[0][1] = 0.943367f;
        layer->plane[1][0] = 0.258819f;
        layer->plane[1][1] = 0.965926f;
        layer->plane[2][0] = 0.33175f;
        layer->plane[2][1] = -0.943367f;
        layer->plane[3][0] = 0.258819f;
        layer->plane[3][1] = -0.33175f;

        layer->width = 1984;
        layer->height = 1536;
        layer->unused54 = 0;
        layer->matrix_base = MATRIX_WORD(0);
        layer->detail_table = LOD_TABLE_WORD;

        layer->mode2.unused0 = 0;
        layer->mode2.number = i & 3;
        layer->mode2.unused24 = 0;
        layer->mode2.hidden = 0;
        layer->mode2.priority = 0;
        layer->mode2.option = 0;
        layer->mode2.unused30 = 3;
        layer->unused60 = 0;
        matrix = i + 1;
        layer->unused64 = 0;
        layer->top = layer->left = 0;
        layer->sight_y = layer->sight_x = 0;

        layer->spot_height = 16;
        layer->spot_y = 1600;
        layer->spot_width = 16;
        layer->spot_x = 1600;
        layer->spot_range = 1.0f;
        layer->spot_color = 0;
        layer->spot_fog_color = 0;
        layer->scroll_fog = 0;
        layer->spot_start = 0.125f;

        layer->fog_red = 255;
        layer->fog_green = 255;
        layer->fog_blue = 255;
        layer->fog_density = 0.0f;
        layer->fog_attenuation = 0;
        layer->ambient = 128;
        layer->scroll_attenuation = 0;
        layer->fog_ambient = 255;
        layer->fog_start = 0;

        layer->node.serial = matrix;
        layer->node.mode = ROOT_MODE;
        layer->node.scale = 0;
        layer->node.texture_offset = TEXTURE_OFFSET_ON;
        layer->node.color_low = COLOR_TABLE_WORD;
        layer->node.lod = 0;
        layer->node.matrix = matrix;
        layer->node.x = layer->node.y = layer->node.z = 0.0f;
        layer->node.color_middle = 0;
        layer->node.child = LIST_WORD | CHILD_LIST;
        layer->node.color_high = 0;
        layer->node.next = NEXT_NONE;
        layer->node.blend_radius = layer->node.cull_radius = RADIUS_ALWAYS;

        layer->scroll_distance = 1.0f;
        matrix_write(layer_matrices[matrix], &layer_unit_matrix);
    }
    matrix_write(layer_matrices[0], &layer_world_matrix);
    layer_total = 1;
    layer_current = layers;
    layers[0].list_start = layers[0].list_used = 0;
    layers[0].list_end = LIST_ITEMS;
    layer_number = 0;
    return 0;
}

s32 layer_create(s32 size)
{
    if (layer_total > LAYERS - 1) {
        return -1;
    }
    layer_number = layer_total++;
    layers[layer_number - 1].next = LAYER_WORD(layer_number);
    layer_current = &layers[layer_number];
    if (size <= 0) {
        layer_current->list_start = layer_current->list_used = layer_current->list_end = 0;
        layer_current->node.child = LIST_WORD | CHILD_LIST;
    } else {
        size = (size + 7) & 0xFFFF8;
        layer_current->list_end = layers[0].list_end;
        layer_current->list_start = layer_current->list_used = layers[0].list_end - size;
        layers[0].list_end -= size;
        layer_current->node.child = (layer_current->list_start + LIST_WORD) | CHILD_LIST;
    }
    return layer_number;
}

s32 layer_select(s32 number)
{
    if (number >= layer_total) {
        return 0;
    }
    layer_current = &layers[number];
    layer_number = number;
    return 1;
}

s32 layer_count(void)
{
    return layer_total;
}

s32 layer_address(s32 number)
{
    return LAYER_WORD(number);
}

void layer_set_mode(s32 priority, s32 number, s32 option, s32 hidden)
{
    if (priority >= 0) {
        layer_current->mode.priority = layer_current->mode2.priority = priority;
    }
    if (number >= 0) {
        layer_current->mode.number = layer_current->mode2.number = number;
    }
    if (option >= 0) {
        layer_current->mode.option = layer_current->mode2.option = option;
    }
    if (hidden >= 0) {
        layer_current->mode.hidden = layer_current->mode2.hidden = hidden;
    }
}

void layer_set_sun(f32 x, f32 y, f32 z, f32 intensity, s32 ambient)
{
    Layer *layer;

    ambient = ambient < 0 ? 0 : ambient;
    z = -z;
    x = -x;
    layer = layer_current;
    layer->sun_y = y;
    layer->sun_intensity = intensity;
    layer->ambient = ambient < 256 ? ambient : 255;
    layer->sun_z = z;
    layer->sun_x = x;
}

void layer_set_view(f32 x0, f32 y0, f32 x1, f32 y1, f32 left, f32 right, f32 top, f32 bottom)
{
    f32 left_slope, right_slope, top_slope, bottom_slope;
    f32 scale_x, scale_y;
    f32 pixel_x, pixel_y;
    f32 detail;

    layer_current->left = x0 * 16.0f;
    layer_current->top = y0 * 16.0f;
    layer_current->width = (x1 - x0) * 4.0f;
    layer_current->height = (y1 - y0) * 4.0f;
    left_slope = tan_radians(left);
    right_slope = tan_radians(right);
    bottom_slope = tan_radians(bottom);
    top_slope = tan_radians(top);
    scale_x = 1.0 / (left_slope - right_slope);
    scale_y = 1.0 / (top_slope - bottom_slope);
    layer_current->scale_x = scale_x;
    layer_current->scale_y = scale_y;
    layer_current->offset_x = -right_slope * scale_x;
    layer_current->offset_y = -bottom_slope * scale_y;

    if (tan_radians(right_slope) < 0.0f && tan_radians(left_slope) > 0.0f) {
        pixel_x = 1.0 / (scale_x * (2.0 * (y1 - y0)));
    } else {
        pixel_x = tan_radians(left - right) / (2.0 * (y1 - y0));
    }
    if (tan_radians(top_slope) < 0.0f && tan_radians(bottom_slope) > 0.0f) {
        pixel_y = 1.0 / (scale_y * (2.0 * (x1 - x0)));
    } else {
        pixel_y = tan_radians(top - bottom) / (2.0 * (x1 - x0));
    }
    detail = 0.5 / FAST_SQRT(pixel_x * pixel_x + pixel_y * pixel_y);
    layer_current->detail = detail;

    layer_current->plane[0][0] = -sin_radians(right);
    layer_current->plane[0][1] = cos_radians(right);
    layer_current->plane[1][0] = -sin_radians(bottom);
    layer_current->plane[1][1] = cos_radians(bottom);
    layer_current->plane[2][0] = sin_radians(left);
    layer_current->plane[2][1] = -cos_radians(left);
    layer_current->plane[3][0] = sin_radians(top);
    layer_current->plane[3][1] = -cos_radians(top);
}
