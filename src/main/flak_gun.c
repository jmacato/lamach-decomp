#include "translate.h"
#include "camera.h"
#include "prop.h"
#include "task.h"
#include "heap.h"
#include "game.h"
#include "draw.h"
#include "effect.h"
#include "matrix.h"

typedef struct {
    Task task;
    Vec position;
    Angles rotation;
    f32 length;
    f32 speed;
    s16 life;
    s16 time;
} Shell;

typedef struct {
    struct Memory *next;
    s32 pitch;
    s16 turn_speed;
    s16 time;
} FlakGun;

enum {
    MODEL_GUN_BASE = 5531,
    MODEL_GUN_BARREL = 5586
};

#define SHELL_LIFE 60
#define SHELL_MODELS 10
#define HIGHEST_PITCH 14336
#define FIRE_CYCLE 300
#define FIRE_START 100
#define FIRE_INTERVAL 10

extern void flipbook_create_turned();

void flak_shell_run(Shell *shell)
{
    static const s32 models[SHELL_MODELS] = {
        6270, 6271, 6272, 6273, 6274, 6275, 6276, 6277, 6278, 6279,
    };
    Matrix matrix;

    if ((game_flags & GAME_END_EFFECTS) || shell->life <= 0) {
        task_delete(shell);
        return;
    }
    if (!(game_flags & GAME_STOP_SHOTS)) {
        shell->life--;
        shell->time++;
        if (shell->life == 1) {
            mat_push_unit();
            translate(&shell->position);
            mat_rotate_yxz(&shell->rotation);
            mat_translate(0.0f, shell->time * 0.16 * shell->time + 5.0,
                (shell->time + 1) * shell->speed + 100.0 + (f32)random_range(0, 20));
            mat_scale(3.0f, 3.0f, 3.0f);
            mat_store(&matrix);
            mat_pop();
            flipbook_create_at(&matrix, 0, FLIPBOOK_GROUND_HIT_FLASH);
        }
    }

    mat_push_unit();
    translate(&shell->position);
    mat_rotate_yxz(&shell->rotation);
    mat_translate(0.0f, 5.0f, shell->time * shell->speed + 100.0);
    mat_scale(1.0f, 1.0f, shell->length);
    model_draw(models[shell->life % SHELL_MODELS]);
    mat_pop();
}

void flak_shell_create(Vec *position, Angles *rotation, f32 speed, f32 length)
{
    Shell *shell = (Shell *)task_create_last(sizeof(Shell), flak_shell_run);
    Vec unused;

    if (shell) {
        shell->position = *position;
        shell->rotation.x = rotation->x;
        shell->rotation.y = rotation->y;
        shell->rotation.z = rotation->z;
        shell->life = SHELL_LIFE;
        shell->time = 0;
        shell->speed = speed;
        shell->length = length;
    }
}

void flak_gun_draw(Prop *prop)
{
    FlakGun *gun = prop->task.memory;

    mat_push_unit();
    TRANSLATE(prop->position);
    mat_rotate_y(prop->rotation.y);
    mat_scale(2.0f, 2.0f, 2.0f);
    model_draw(MODEL_GUN_BASE);
    mat_translate(0.0f, 5.0f, 0.0f);
    mat_rotate_x(gun->pitch);
    model_draw(MODEL_GUN_BARREL);
    mat_pop();
}

void flak_gun_update(Prop *prop)
{
    FlakGun *gun = prop->task.memory;
    u32 yaw;

    if ((game_flags & GAME_END_EFFECTS) || prop->life <= 0) {
        flipbook_create(&prop->position, &vec_zero, &vec_zero, FLIPBOOK_EXPLOSION, 12.0f);
        flipbook_create(&prop->position, &vec_zero, 0, FLIPBOOK_EXPLOSION_FIRE, 3.0f);
        flipbook_create_turned(&prop->position, &vec_zero, &vec_zero, FLIPBOOK_GROUND_HIT_BASE, 5.0,
            0, random_range(0, 65536));
        flipbook_create_turned(&prop->position, &vec_zero, &vec_zero, FLIPBOOK_GROUND_HIT_1, 4.0,
            0, random_range(0, 65536));
        flipbook_create_turned(&prop->position, &vec_zero, &vec_zero, FLIPBOOK_GROUND_HIT_2, 4.0,
            0, random_range(0, 65536));
        prop->flags = PROP_REMOVE;
        return;
    }

    if (camera.position.y * 64.0f < gun->pitch)
        gun->pitch -= gun->turn_speed * 2;
    if (camera.position.y * 64.0f > gun->pitch)
        gun->pitch += gun->turn_speed * 2;

    yaw = atan2_radians(camera.position.z - prop->position.z, camera.position.x - prop->position.x)
        / 3.141592 / 2.0 * 65536.0 + 49152.0;
    yaw %= 65536;
    if (prop->rotation.y > yaw)
        prop->rotation.y -= gun->turn_speed * 2;
    if (prop->rotation.y < yaw)
        prop->rotation.y += gun->turn_speed * 2;
    prop->rotation.y %= 65536;

    if (gun->pitch > 61440)
        gun->pitch = 0;
    if (gun->pitch > HIGHEST_PITCH)
        gun->pitch = HIGHEST_PITCH;

    gun->time++;
    gun->time %= FIRE_CYCLE;
    if (gun->time % FIRE_INTERVAL == 0 && gun->time > FIRE_START) {
        Vec place = prop->position;

        prop->rotation.x += gun->pitch;
        place.y += 5.0;
        flak_shell_create(&place, &prop->rotation, 15.0f, 10.0f);
        prop->rotation.x -= gun->pitch;
    }
}

void flak_gun_start(Prop *prop)
{
    FlakGun *gun = prop->task.memory = heap_alloc(sizeof(FlakGun));

    if (gun) {
        gun->next = 0;
        gun->pitch = 0;
        gun->turn_speed = 16;
        gun->time = 0;
    }
}

const PropKind prop_kinds[] = {
    {
        0, { 0, 0, 0 }, prop_tumble_update, prop_model_draw, 0, 0,
        32, 21, 3.0f, 2.0f, 5.0f, { 40.0f, 40.0f, 40.0f }, { 0.0f, 0.0f, 0.0f }, -1.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, PROP_IS_WEAPON | PROP_DRAW_ALWAYS,
    },
    {
        6412, { 6412, 6412, 6412 }, 0, prop_model_draw, 0, 0,
        5, 31, 0.0f, 0.0f, 3.0f, { 10.0f, 10.0f, 10.0f }, { 0.0f, 0.0f, 0.0f }, -1.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, 0,
    },
    {
        6412, { 6412, 6412, 6412 }, prop_bomb_update, prop_model_draw, 0, 0,
        1, 47, 5.0f, 25.0f, 10.0f, { 300.0f, 300.0f, 300.0f }, { 0.0f, 0.0f, 0.0f }, -1.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, PROP_IS_WEAPON,
    },
    {
        5936, { 5936, 5936, 5936 }, prop_tumble_update_moving, prop_model_draw, 0, 0,
        4, 17, 5.0f, 16.0f, 10.0f, { 100.0f, 100.0f, 100.0f }, { 0.0f, 0.0f, 0.0f }, -1.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, PROP_IS_WEAPON,
    },
    {
        5937, { 5937, 5937, 5937 }, prop_tumble_update_moving, prop_model_draw, 0, 0,
        4, 17, 5.0f, 16.0f, 10.0f, { 100.0f, 100.0f, 100.0f }, { 0.0f, 0.0f, 0.0f }, -1.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, PROP_IS_WEAPON,
    },
    {
        5938, { 5938, 5938, 5938 }, prop_tumble_update_moving, prop_model_draw, 0, 0,
        4, 17, 5.0f, 16.0f, 10.0f, { 100.0f, 100.0f, 100.0f }, { 0.0f, 0.0f, 0.0f }, -1.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, PROP_IS_WEAPON,
    },
    {
        5939, { 5939, 5939, 5939 }, prop_tumble_update_moving, prop_model_draw, 0, 0,
        4, 17, 5.0f, 16.0f, 10.0f, { 100.0f, 100.0f, 100.0f }, { 0.0f, 0.0f, 0.0f }, -1.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, PROP_IS_WEAPON,
    },
    {
        0, { 0, 0, 0 }, prop_gun_mount_update, prop_gun_mount_draw, 0, 0,
        32, 10, 0.0f, 400.0f, 500.0f, { 2000.0f, 2000.0f, 1000.0f }, { 0.0f, 0.0f, 12.0f }, 150.0f,
            { 0.0f, 0.0f, -12.0f }, 150.0f, PROP_DRAW_ALWAYS,
    },
    {
        5817, { 0, 0, 0 }, prop_mount_update, prop_model_draw, 0, 0,
        16, 20, 0.0f, 400.0f, 500.0f, { 500.0f, 1000.0f, 300.0f }, { 0.0f, 0.0f, 10.0f }, 100.0f,
            { 0.0f, 0.0f, -10.0f }, 100.0f, PROP_DRAW_ALWAYS,
    },
    {
        5818, { 0, 0, 0 }, prop_mount_update, prop_model_draw, 0, 0,
        16, 20, 0.0f, 400.0f, 500.0f, { 500.0f, 1000.0f, 300.0f }, { 0.0f, 0.0f, 10.0f }, 100.0f,
            { 0.0f, 0.0f, -10.0f }, 100.0f, PROP_DRAW_ALWAYS,
    },
    {
        MODEL_GUN_BASE, { 0, 0, 0 }, flak_gun_update, flak_gun_draw, flak_gun_start, 0,
        16, 2000, 0.0f, 400.0f, 2000.0f, { 1000.0f, 1000.0f, 1000.0f }, { 0.0f, 5.0f, 0.0f }, 100.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, PROP_DRAW_ALWAYS,
    },
    {
        1988, { 0, 0, 0 }, prop_tumble_update, prop_model_draw, 0, 0,
        32, 21, 1.0f, 1.0f, 3.0f, { 10.0f, 10.0f, 10.0f }, { 0.0f, 0.0f, 0.0f }, -1.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, PROP_IS_WEAPON,
    },
    {
        0, { 0, 0, 0 }, prop_launcher_update, prop_launcher_draw, 0, 0,
        40, 200, 20.0f, 200.0f, 2000.0f, { 1000.0f, 1000.0f, 1000.0f }, { 0.0f, 5.0f, 7.0f }, 100.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, PROP_DRAW_ALWAYS,
    },
    {
        2765, { 0, 0, 0 }, prop_mount_update, prop_model_draw, 0, 0,
        16, 10, 0.0f, 400.0f, 500.0f, { 500.0f, 1000.0f, 200.0f }, { 0.0f, 0.0f, 10.0f }, 100.0f,
            { 0.0f, 0.0f, -10.0f }, 100.0f, PROP_DRAW_ALWAYS,
    },
    {
        3509, { 0, 0, 0 }, prop_bomb_update, prop_model_shadow_draw, 0, 0,
        1, 120, 3.0f, 400.0f, 20.0f, { 300.0f, 300.0f, 100.0f }, { 0.0f, 0.0f, 10.0f }, 100.0f,
            { 0.0f, 0.0f, -10.0f }, 100.0f, 0,
    },
    {
        3509, { 0, 0, 0 }, prop_bomb_update, prop_model_shadow_draw, 0, 0,
        1, 120, 3.0f, 400.0f, 20.0f, { 300.0f, 300.0f, 100.0f }, { 0.0f, 0.0f, 10.0f }, 100.0f,
            { 0.0f, 0.0f, -10.0f }, 100.0f, 0,
    },
    {
        6528, { 0, 0, 0 }, aircraft_turret_update, aircraft_turret_draw, aircraft_large_turret_start, 0,
        12, 30, 0.0f, 3249.0f, 4000.0f, { 1000.0f, 1000.0f, 1000.0f }, { 0.0f, 0.0f, 0.0f }, -1.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, PROP_DRAW_ALWAYS,
    },
    {
        6528, { 0, 0, 0 }, aircraft_turret_update, aircraft_turret_draw, aircraft_medium_turret_start, 0,
        8, 60, 0.0f, 841.0f, 2000.0f, { 1000.0f, 1000.0f, 1000.0f }, { 0.0f, 0.0f, 0.0f }, -1.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, PROP_DRAW_ALWAYS,
    },
    {
        6528, { 0, 0, 0 }, aircraft_turret_update, aircraft_turret_draw, aircraft_small_turret_start, 0,
        4, 100, 0.0f, 225.0f, 2000.0f, { 1000.0f, 1000.0f, 1000.0f }, { 0.0f, 0.0f, 0.0f }, -1.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, PROP_DRAW_ALWAYS,
    },
    {
        6528, { 0, 0, 0 }, aircraft_breakable_update, aircraft_breakable_draw, 0, 0,
        6, 100, 0.0f, 289.0f, 200.0f, { 100.0f, 100.0f, 100.0f }, { 0.0f, 0.0f, 0.0f }, -1.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, 0,
    },
    {
        6406, { 0, 0, 0 }, prop_upright_update_moving, prop_model_draw, 0, 0,
        4, 47, 5.0f, 50.0f, 10.0f, { 200.0f, 100.0f, 200.0f }, { 0.0f, 0.0f, 0.0f }, -1.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, PROP_IS_WEAPON,
    },
    {
        6407, { 0, 0, 0 }, prop_upright_update_moving, prop_model_draw, 0, 0,
        4, 47, 5.0f, 50.0f, 10.0f, { 200.0f, 100.0f, 200.0f }, { 0.0f, 0.0f, 0.0f }, -1.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, PROP_IS_WEAPON,
    },
    {
        6246, { 0, 0, 0 }, prop_upright_update_moving, prop_model_draw, 0, 0,
        4, 37, 6.0f, 50.0f, 10.0f, { 200.0f, 100.0f, 200.0f }, { 0.0f, 0.0f, 0.0f }, -1.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, PROP_IS_WEAPON,
    },
    {
        6247, { 0, 0, 0 }, prop_upright_update_moving, prop_model_draw, 0, 0,
        4, 37, 6.0f, 50.0f, 10.0f, { 200.0f, 100.0f, 200.0f }, { 0.0f, 0.0f, 0.0f }, -1.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, PROP_IS_WEAPON,
    },
    {
        6248, { 0, 0, 0 }, prop_upright_update_moving, prop_model_draw, 0, 0,
        4, 37, 6.0f, 50.0f, 10.0f, { 200.0f, 100.0f, 200.0f }, { 0.0f, 0.0f, 0.0f }, -1.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, PROP_IS_WEAPON,
    },
    {
        6400, { 0, 0, 0 }, prop_upright_update_moving, prop_model_draw, 0, 0,
        4, 107, 5.0f, 50.0f, 10.0f, { 500.0f, 100.0f, 500.0f }, { 0.0f, 0.0f, 0.0f }, -1.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, PROP_IS_WEAPON,
    },
    {
        5926, { 0, 0, 0 }, prop_upright_update_moving, prop_model_draw, 0, 0,
        4, 17, 5.0f, 16.0f, 20.0f, { 200.0f, 100.0f, 200.0f }, { 0.0f, 0.0f, 0.0f }, -1.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, PROP_IS_WEAPON,
    },
    {
        4687, { 0, 0, 0 }, prop_upright_update_moving, prop_model_draw, 0, 0,
        4, 88, 5.0f, 40.0f, 20.0f, { 200.0f, 100.0f, 200.0f }, { 0.0f, 0.0f, 0.0f }, -1.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, PROP_IS_WEAPON,
    },
    {
        4688, { 0, 0, 0 }, prop_upright_update_moving, prop_model_draw, 0, 0,
        4, 88, 5.0f, 40.0f, 20.0f, { 200.0f, 100.0f, 200.0f }, { 0.0f, 0.0f, 0.0f }, -1.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, PROP_IS_WEAPON,
    },
    {
        4073, { 0, 0, 0 }, prop_upright_update_moving, prop_model_draw, 0, 0,
        4, 66, 0.0f, 300.0f, 30.0f, { 800.0f, 200.0f, 800.0f }, { -5.0f, 5.0f, 0.0f }, 80.0f,
            { 5.0f, 5.0f, 0.0f }, 80.0f, PROP_IS_WEAPON,
    },
    {
        4075, { 0, 0, 0 }, prop_upright_update_moving, prop_model_draw, 0, 0,
        4, 47, 0.0f, 100.0f, 10.0f, { 400.0f, 100.0f, 400.0f }, { 0.0f, 5.0f, 0.0f }, 40.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, PROP_IS_WEAPON,
    },
    {
        4077, { 0, 0, 0 }, prop_upright_update_moving, prop_model_draw, 0, 0,
        4, 37, 0.0f, 100.0f, 10.0f, { 400.0f, 100.0f, 400.0f }, { 0.0f, 5.0f, 0.0f }, 40.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, PROP_IS_WEAPON,
    },
    {
        1186, { 0, 0, 0 }, prop_held_update, prop_held_draw, 0, 0,
        6, 66, 5.0f, 30.0f, 10.0f, { 100.0f, 100.0f, 100.0f }, { 0.0f, 0.0f, 0.0f }, -1.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, PROP_IS_WEAPON | PROP_DRAW_FAR,
    },
    {
        5840, { 0, 0, 0 }, la_bonus_car_update, la_bonus_car_draw, la_bonus_car_start, 0,
        8, 10, 5.0f, 400.0f, 1000.0f, { 4000.0f, 4000.0f, 4000.0f }, { 0.0f, 0.0f, 0.0f }, -1.0f,
            { 0.0f, 0.0f, 0.0f }, -1.0f, PROP_DRAW_FAR,
    },
};

const s32 prop_kind_count = COUNT(prop_kinds);
