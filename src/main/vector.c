#include "translate.h"
#include "fast_sqrt.h"
#include "model.h"
#include "camera.h"
#include "draw.h"
#include "enemy.h"
#include "layer.h"
#include "render.h"
#include "system.h"
#include "vector.h"

/* Draws into one of the reserved display lists while it has room, else into the main list. */
#define DRAW_WITH(used, left, list, draw) \
    used++; \
    if (--left >= 0 && model_limit) \
        layer_select(list); \
    draw; \
    SELECT_LAYER(world_layer)

void model_draw(u32 number)
{
    if (number <= model_limit) {
        const ModelEntry *model = &model_table[number];

        node_draw_model(model->address, model->radius, 0);
    }
}

void model_draw_always(u32 number)
{
    if (number <= model_limit) {
        const ModelEntry *model = &model_table[number];

        node_draw_model(model->address, 0, 0);
    }
}

void model_draw_address(s32 address)
{
    if (address && model_limit)
        node_draw_list(address, 0);
}

void model_draw_prop(s32 number)
{
    DRAW_WITH(enemy_models_drawn, enemy_models_left, enemy_layer_normal, model_draw(number));
}

void model_draw_prop_address(s32 address)
{
    DRAW_WITH(enemy_models_drawn, enemy_models_left, enemy_layer_normal, model_draw_address(address));
}

void model_draw_enemy(s32 number)
{
    DRAW_WITH(enemy_hit_models_drawn, enemy_hit_models_left, enemy_layer_hit, model_draw(number));
}

void model_draw_enemy_address(s32 address)
{
    DRAW_WITH(enemy_hit_models_drawn, enemy_hit_models_left, enemy_layer_hit, model_draw_address(address));
}

void model_draw_far(s32 number)
{
    DRAW_WITH(extra_count, extra_room, layer_extra, model_draw(number));
}

void model_draw_far_address(s32 address)
{
    DRAW_WITH(extra_count, extra_room, layer_extra, model_draw_address(address));
}

void model_draw_effect(s32 number)
{
    DRAW_WITH(effect_layer_count, effect_layer_budget, effect_layer, model_draw(number));
}

void rom_bank_select(s32 mode)
{
    if (rom_bank != mode) {
        crom_select_bank(mode);
        rom_bank = mode;
    }
}

Vec vec_zero = { 0.0f, 0.0f, 0.0f };
Vec vec_diagonal = { 0.5773f, 0.5773f, 0.5773f };
s32 debug_page = 0;
s32 debug_mode = 0;

Vec vec_unit(const Vec *from)
{
    f32 length = FAST_SQRT(from->x * from->x + from->y * from->y + from->z * from->z);

    if (length < 0.0001) {
        return vec_zero;
    } else {
        Vec unit;

        unit.x = from->x / length;
        unit.y = from->y / length;
        unit.z = from->z / length;
        return unit;
    }
}

f32 vec_normalize(const Vec *from, Vec *to)
{
    f32 length = FAST_SQRT(from->x * from->x + from->y * from->y + from->z * from->z);

    if (length < 1e-6) {
        length = 0.0f;
        *to = vec_zero;
    } else {
        to->x = from->x / length;
        to->y = from->y / length;
        to->z = from->z / length;
    }
    return length;
}

f32 vec_dot(const Vec *a, const Vec *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

f32 float_modulo(f32 value, f32 step)
{
    f32 whole;

    if (step == float_zero)
        return float_zero;
    step = ABS(step);
    whole = value / step;
    float_split(whole, &whole);
    return value - step * whole;
}

u32 random_first = 0x3A8D7079;
u32 random_second = 0x20B19EE5;
u32 random_last = 0x76CB7AD;

s32 random_range(s32 low, s32 high)
{
    s32 result;

    random_first += 0x2F112769 + random_second;
    random_second += 0x16C716CB + random_last;
    if (low >= high) {
        result = low;
    } else {
        random_last = (random_first + random_second) % 0x68CB05BD;
        result = (random_last >> 8) % (u32)(high - low + 1) + low;
    }
    return result;
}

f32 vec_distance(const Vec *a, const Vec *b)
{
    f32 x = a->x - b->x;
    f32 y = a->y - b->y;
    f32 z = a->z - b->z;

    return FAST_SQRT(x * x + y * y + z * z);
}

f32 vec_distance_xz(const Vec *a, const Vec *b)
{
    f32 x = a->x - b->x;
    f32 z = a->z - b->z;

    return FAST_SQRT(x * x + z * z);
}

f32 vec_distance_squared(const Vec *a, const Vec *b)
{
    f32 x = a->x - b->x;
    f32 y = a->y - b->y;
    f32 z = a->z - b->z;

    return x * x + y * y + z * z;
}

f32 vec_distance_xz_squared(const Vec *a, const Vec *b)
{
    f32 x = a->x - b->x;
    f32 z = a->z - b->z;

    return x * x + z * z;
}

f32 vec_length_squared(const Vec *vector)
{
    return vector->x * vector->x + vector->y * vector->y + vector->z * vector->z;
}

f32 vec_length(const Vec *vector)
{
    return FAST_SQRT(vector->x * vector->x + vector->y * vector->y + vector->z * vector->z);
}

void vec_to_angles(const Vec *direction, Angles *angles)
{
    angles->x = (s16)atan2_angle(direction->y,
                                FAST_SQRT(direction->x * direction->x + direction->z * direction->z));
    angles->y = (s16)atan2_angle(-direction->x, direction->z);
    angles->z = 0;
}

void vec_aim_angles(const Vec *direction, Angles *angles)
{
    angles->x = (s16)atan2_angle(direction->y,
                                FAST_SQRT(direction->x * direction->x + direction->z * direction->z));
    angles->y = (s16)atan2_angle(-direction->x, direction->z);
    angles->z = 0;
}

void angles_wrap(Angles *angles)
{
    angles->x = (s16)angles->x;
    angles->y = (s16)angles->y;
    angles->z = (s16)angles->z;
}

char *number_to_text_zeros(int value, int digits, char *text)
{
    int negative = value < 0;

    text[digits--] = 0;
    while (value != 0 && digits >= 0) {
        text[digits--] = value % 10 + '0';
        value /= 10;
    }
    while (digits >= 0)
        text[digits--] = '0';
    if (negative)
        text[0] = '-';
    return text;
}

char *number_to_text_spaces(int value, int digits, char *text)
{
    int negative;

    if (value < 0) {
        negative = 1;
        value = -value;
    } else {
        negative = 0;
    }
    text[digits--] = 0;
    while (digits >= 0) {
        text[digits--] = value % 10 + '0';
        value /= 10;
        if (value == 0)
            break;
    }
    if (negative)
        text[digits--] = '-';
    while (digits >= 0)
        text[digits--] = ' ';
    return text;
}

char *number_to_text(int value, char *text)
{
    char *end = text;
    char *last;
    int negative;

    if (value < 0) {
        negative = 1;
        value = -value;
    } else {
        negative = 0;
    }
    while (value > 0) {
        *end++ = value % 10 + '0';
        value /= 10;
    }
    if (negative)
        *end++ = '-';
    *end = 0;
    for (last = end - 1; last > text; last--, text++) {
        char c = *text;

        *text = *last;
        *last = c;
    }
    return text;
}

char *text_append(char *to, const char *from)
{
    char *start = to;

    while (*to)
        to++;
    while (*from)
        *to++ = *from++;
    *to = 0;
    return start;
}
