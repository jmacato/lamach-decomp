#include "translate.h"
#include "camera.h"
#include "light.h"
#include "task.h"
#include "game.h"
#include "effect.h"
#include "layer.h"
#include "vector.h"

/* An effect shows one model of each list in each frame. The end of a list is -1. */
typedef struct {
    s32 *left;
    s32 *middle;
    s32 *right;
    s32 flash;
    s32 faces_camera;
} FlipbookKind;

typedef struct {
    Task task;
    s32 node;
    Matrix matrix;
    Vec drift;
    s16 frame;
    u16 spare1;
    u16 spare2;
    u16 left_done;
    u16 middle_done;
    u16 right_done;
    u16 fixed;
    u16 done;
    u16 kind;
} Flipbook;

extern void model_node_scale();

/* A flash makes the world brighter and leaves a glow at its place. */
#define FLASH_LEVEL 128
#define FLASH_SPOT_TIME 8
#define GLOW_TIME 30

#define SMOKE_NEAR_LIMIT 20.0

#define DRAW(list, index) \
    effect_layer_count++; \
    effect_layer_budget--; \
    if (effect_layer_budget >= 0) \
        model_node_draw(flipbook_kinds[effect->kind].list[index], effect->node)

#define CREATE(position, drift, direction, fixed, kind, scale) \
    { \
        Angles angles; \
        Vec turned; \
        \
        mat_push_unit(); \
        mat_translate(position->x, position->y, position->z); \
        if (direction && (direction->x != 0.0 || direction->y != 0.0 || direction->z != 0.0)) { \
            angles.y = 0; \
            angles.x = atan2_angle(-direction->z, direction->y); \
            mat_push_unit(); \
            rotate_x(-angles.x); \
            mat_apply(*direction, &turned); \
            angles.z = atan2_angle(turned.x, turned.y); \
            mat_pop(); \
            mat_rotate_yxz(&angles); \
        } \
        mat_scale(scale, scale, scale); \
        flipbook_create_here(position, drift, fixed, kind); \
        mat_pop(); \
    }

static __inline__ void rotate_x(s32 angle)
{
    if (angle)
        mat_rotate_x(angle);
}

static __inline__ void move(Flipbook *effect, const Vec *drift)
{
    if (drift)
        model_node_move(effect->node, &effect->matrix, drift);
}

const Vec valley_effect_drift = {
    0.0f, 0.0f, 3.508772f,
};

FlipbookKind flipbook_kinds[] = {
    { burst2_flash_models, 0, 0, 0, 1 },
    { hit_burst_1_frames, 0, 0, 0, 1 },
    { big_blast_frames, 0, 0, 0, 0 },
    { explosion_frames, 0, 0, 0, 1 },
    { debris_blast_frames, 0, 0, 0, 1 },
    { explosion_fire_frames, 0, 0, 0, 0 },
    { explosion_flash_frames, 0, 0, 1, 1 },
    { wreck_spark_frames, 0, 0, 0, 0 },
    { step_dust_frames, 0, 0, 0, 0 },
    { dust_hit_frames, 0, 0, 0, 0 },
    { explosion_fire_frames, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0 },
    { move_dust_1_frames, 0, 0, 0, 0 },
    { move_dust_2_frames, 0, 0, 0, 0 },
    { move_dust_3_frames, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0 },
    { ground_hit_top_frames, 0, 0, 0, 0 },
    { ground_hit_1_frames, 0, 0, 0, 0 },
    { ground_hit_2_frames, 0, 0, 0, 0 },
    { ground_hit_3_frames, 0, 0, 0, 0 },
    { ground_hit_base_frames, 0, 0, 0, 0 },
    { ground_hit_low_frames, 0, 0, 0, 0 },
    { ground_hit_rise_frames, 0, 0, 0, 0 },
    { effect_23_frames, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0 },
    { fire_cloud_frames, 0, 0, 0, 1 },
    { big_blast_cloud_frames, 0, 0, 0, 0 },
    { ground_hit_flash_frames, 0, 0, 0, 1 },
    { boss_blast_frames, 0, 0, 0, 1 },
    { ground_hit_1_fast_frames, 0, 0, 0, 0 },
    { ground_hit_2_fast_frames, 0, 0, 0, 0 },
    { ground_hit_3_fast_frames, 0, 0, 0, 0 },
    { ground_hit_low_fast_frames, 0, 0, 0, 0 },
    { ground_hit_base_fast_frames, 0, 0, 0, 0 },
    { smoke_cloud_frames, 0, 0, 0, 0 },
    { missile_burst_frames, 0, 0, 0, 0 },
    { water_spray_1_frames, 0, 0, 0, 0 },
    { water_spray_2_frames, 0, 0, 0, 0 },
    { water_spray_3_frames, 0, 0, 0, 0 },
    { water_blast_1_frames, 0, 0, 0, 0 },
    { water_blast_2_frames, 0, 0, 0, 0 },
    { water_blast_3_frames, 0, 0, 0, 0 },
    { water_mist_frames, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 1 },
    { prop_blast_frames, 0, 0, 0, 0 },
    { prop_blast_smoke_frames, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0 },
    { effect_47_frames, 0, 0, 0, 1 },
    { spark_hit_frames, 0, 0, 0, 1 },
    { metal_hit_frames, 0, 0, 0, 1 },
    { water_hit_splash_frames, 0, 0, 0, 0 },
    { water_hit_foam_frames, 0, 0, 0, 0 },
    { effect_52_frames, 0, 0, 0, 0 },
    { thin_smoke_frames, 0, 0, 0, 1 },
    { prop_blast_smoke_fast_frames, 0, 0, 0, 0 },
    { ground_hit_dust_frames, 0, 0, 0, 0 },
    { ground_hit_far_cloud_frames, 0, 0, 0, 0 },
    { ground_hit_near_frames, 0, 0, 0, 0 },
    { ground_hit_far_glow_frames, 0, 0, 0, 1 },
    { soft_hit_frames, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 1 },
    { water_wake_frames, 0, 0, 0, 0 },
    { water_wake_foam_frames, 0, 0, 0, 0 },
    { water_leave_splash_frames, 0, 0, 0, 0 },
    { water_enter_splash_frames, 0, 0, 0, 0 },
    { water_hit_late_foam_frames, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0 },
    { effect_67_frames, 0, 0, 0, 0 },
    { spark_flash_frames, 0, 0, 0, 0 },
    { water_stream_frames, 0, 0, 0, 0 },
    { movie_explosion_frames, 0, 0, 0, 0 },
    { beam_ring_frames, 0, 0, 0, 1 },
    { beam_frames, 0, 0, 0, 1 },
    { beam_core_frames, 0, 0, 0, 0 },
    { effect_74_frames, 0, 0, 0, 0 },
    { ground_smoke_frames, 0, 0, 0, 0 },
    { town_water_hit_frames, 0, 0, 0, 0 },
    { under_water_frames, 0, 0, 0, 0 },
    { fire_cloud_frames, 0, 0, 0, 1 },
    { big_blast_cloud_frames, 0, 0, 0, 0 },
};

void flipbook_run(Flipbook *effect)
{
    Vec offset;
    f32 distance;

    if ((game_flags & GAME_END_EFFECTS) || effect->done) {
        model_node_free(effect->node);
        task_delete(effect);
        return;
    }
    if (!(game_flags & GAME_STOP_EFFECTS) && effect->fixed != 1) {
        move(effect, &effect->drift);
        if (stage_number == STAGE_VALLEY_OF_FIRE)
            model_node_move(effect->node, &effect->matrix, &valley_effect_drift);
    }
    if (flipbook_kinds[effect->kind].faces_camera) {
        mat_push_empty();
        mat_load(&effect->matrix);
        mat_multiply(&camera.heading);
        model_node_set_matrix(effect->node, 0);
        mat_pop();
    }
    switch (effect->kind) {
    case FLIPBOOK_EXPLOSION_FIRE:
        DRAW(left, effect->frame);
        break;
    case FLIPBOOK_THIN_SMOKE:
        mat_push_empty();
        mat_load(&effect->matrix);
        mat_apply(vec_zero, &offset);
        VEC_DEC(offset, camera.position);
        distance = vec_length(&offset);
        mat_pop();
        effect_layer_count++;
        effect_layer_budget--;
        if (effect_layer_budget >= 0 && distance > SMOKE_NEAR_LIMIT)
            model_node_draw(flipbook_kinds[effect->kind].left[effect->frame / 3], effect->node);
        break;
    case FLIPBOOK_FIRE_CLOUD_SLOW:
    case FLIPBOOK_BIG_BLAST_CLOUD_SLOW:
        DRAW(left, effect->frame / 2);
        break;
    case FLIPBOOK_SPARK_FLASH:
        DRAW(left, effect->frame / 3);
        break;
    default:
        if (!effect->left_done) {
            DRAW(left, effect->frame);
        }
        if (!effect->middle_done) {
            DRAW(middle, effect->frame);
        }
        if (!effect->right_done) {
            DRAW(right, effect->frame);
        }
        break;
    }
    if (game_flags & GAME_STOP_EFFECTS)
        return;
    effect->frame++;
    switch (effect->kind) {
    case FLIPBOOK_MOVE_DUST_1:
    case FLIPBOOK_MOVE_DUST_2:
    case FLIPBOOK_MOVE_DUST_3:
        model_node_scale(effect->node, &effect->matrix, effect->frame * 0.1 + 1.0);
        if (flipbook_kinds[effect->kind].left[effect->frame] == -1)
            effect->done = 1;
        break;
    case FLIPBOOK_SPARK_FLASH:
        model_node_scale(effect->node, &effect->matrix, (f32)effect->frame * 0.02 + 1.0);
        if (flipbook_kinds[effect->kind].left[effect->frame / 3] == -1)
            effect->done = 1;
        break;
    case FLIPBOOK_THIN_SMOKE:
        if (flipbook_kinds[effect->kind].left[effect->frame / 3] == -1)
            effect->done = 1;
        break;
    case FLIPBOOK_FIRE_CLOUD_SLOW:
    case FLIPBOOK_BIG_BLAST_CLOUD_SLOW:
        if (flipbook_kinds[effect->kind].left[effect->frame / 2] == -1)
            effect->done = 1;
        break;
    default:
        if (!effect->left_done && flipbook_kinds[effect->kind].left[effect->frame] == -1)
            effect->left_done = 1;
        if (!effect->middle_done && flipbook_kinds[effect->kind].middle[effect->frame] == -1)
            effect->middle_done = 1;
        if (!effect->right_done && flipbook_kinds[effect->kind].right[effect->frame] == -1)
            effect->right_done = 1;
        if (effect->left_done && effect->middle_done && effect->right_done)
            effect->done = 1;
        break;
    }
}

void flipbook_create_here(const Vec *position, const Vec *drift, s32 fixed, s32 kind)
{
    Flipbook *effect;
    s32 node;
    Vec unused[2];

    node = model_node_alloc();
    if (node < 0)
        return;
    effect = task_create_after(sizeof(Flipbook), flipbook_run, effect_layer_task);
    if (effect) {
        effect->done = 0;
        effect->kind = kind;
        effect->spare2 = 0;
        effect->spare1 = 0;
        effect->frame = 0;
        effect->fixed = fixed;
        effect->node = node;
        effect->drift = *drift;
        mat_store(&effect->matrix);
        model_node_set_matrix(effect->node, 0);
        if (flipbook_kinds[kind].left == 0)
            effect->left_done = 1;
        else
            effect->left_done = 0;
        if (flipbook_kinds[kind].middle == 0)
            effect->middle_done = 1;
        else
            effect->middle_done = 0;
        if (flipbook_kinds[kind].right == 0)
            effect->right_done = 1;
        else
            effect->right_done = 0;
        if (flipbook_kinds[kind].flash) {
            light.spot_time = FLASH_SPOT_TIME;
            explosion_glow_time = GLOW_TIME;
            explosion_glow_position = *position;
            explosion_glow_position.y += 1.0f;
            light.flash = light.flash >= FLASH_LEVEL ? light.flash : FLASH_LEVEL;
        }
    } else {
        model_node_free(node);
    }
}

void flipbook_create(const Vec *position, const Vec *drift, const Vec *direction, s32 kind, f32 scale)
{
    CREATE(position, drift, direction, 0, kind, scale);
}

void flipbook_create_at(const Matrix *matrix, const Vec *drift, s32 kind)
{
    Vec unused;

    mat_push_empty();
    mat_load(matrix);
    flipbook_create_here(&vec_zero, drift, 0, kind);
    mat_pop();
}

void flipbook_create_turned(const Vec *position, const Vec *drift, const Vec *direction, s32 kind, f32 scale,
    s32 roll, s32 yaw)
{
    Angles angles;
    Vec turned;

    mat_push_unit();
    mat_translate(position->x, position->y, position->z);
    if (direction && (direction->x != 0.0f || direction->y != 0.0f || direction->z != 0.0f)) {
        angles.y = yaw;
        angles.x = atan2_angle(-direction->z, direction->y);
        mat_push_unit();
        rotate_x(-angles.x);
        mat_apply(*direction, &turned);
        angles.z = atan2_angle(turned.x, turned.y) + roll;
        mat_pop();
    } else {
        angles.x = 0;
        angles.y = yaw;
        angles.z = roll;
    }
    mat_rotate_yxz(&angles);
    mat_scale(scale, scale, scale);
    flipbook_create_here(position, drift, 0, kind);
    mat_pop();
}

void flipbook_create_facing(const Vec *position, const Vec *drift, const Vec *direction, s32 kind, f32 scale)
{
    Angles angles;
    f32 length = vec_length(direction);

    angles.y = -atan2_angle(direction->x, direction->z);
    angles.x = atan2_angle(direction->y, length);
    angles.z = 0;
    mat_push_unit();
    mat_translate(position->x, position->y, position->z);
    mat_rotate_yxz(&angles);
    mat_scale(scale, scale, scale);
    flipbook_create_here(position, drift, 0, kind);
    mat_pop();
}

void explosion_glow_clear(void)
{
    explosion_glow_time = 0;
}

void effect_layer_run(void)
{
    if (effect_layer_budget > 0) {
        SELECT_LAYER(effect_layer);
    }
}

void flipbook_create_fixed(const Vec *position, const Vec *drift, const Vec *direction, s32 kind, f32 scale)
{
    CREATE(position, drift, direction, 1, kind, scale);
}
