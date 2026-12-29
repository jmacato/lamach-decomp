#include "translate.h"
#include "fast_sqrt.h"
#include "camera.h"
#include "vehicle.h"
#include "prop.h"
#include "task.h"
#include "heap.h"
#include "game.h"
#include "path.h"
#include "ai.h"
#include "boss.h"
#include "draw.h"
#include "effect.h"
#include "image.h"
#include "render.h"
#include "shot.h"
#include "sound.h"
#include "stage.h"
#include "tiles.h"
#include "rom/other.h"
#include "vector.h"
#include "matrix.h"

typedef struct { Vec position, direction; } Burst;

typedef struct {
    struct Memory *next;
    s16 mode;
    s16 time;
    s16 round;
    s16 captain_motion;
    f32 captain_frame;
    s16 crew_motions[2];
    f32 crew_frames[2];
    s16 crash_time;
    s32 hatch_angle;
} Aircraft;

typedef struct {
    struct Memory *next;
    s32 pitch;
    s32 yaw;
    s32 highest;
    s32 lowest;
    f32 height;
    u32 turn_speed;
    s16 burst;
    f32 far;
    f32 near;
    u32 body;
    s32 barrel;
    s32 wreck;
    s16 wait;
    s16 shots;
    s16 time;
    s16 time_total;
    s16 dead;
} Turret;

typedef struct {
    Task task;
    Vec position;
    f32 speed;
    f32 limit;
    s32 model;
    s16 time;
    Angles rotation;
    s32 end_angle;
} Effect;

extern s32 aircraft_hatch_open;
extern s32 aircraft_hatch_angle;
extern s16 aircraft_armor;
extern s16 aircraft_core_health;
extern f32 aircraft_fall_height;
extern s16 aircraft_shown_health;
extern s16 aircraft_crew_mood;

extern void camera_shake_up();
extern void flak_shell_create();
extern void explosion_create();
extern void explosion_create_low();
extern void ship_chain_explosion_create();
extern void fragment_burst_create_large();
extern void smoke_column_create_dense();

enum {
    MODEL_LARGE_TURRET = 388,
    MODEL_LARGE_BARREL = 389,
    MODEL_LARGE_WRECK = 390,
    MODEL_BREAKABLE = 1359,
    MODEL_BREAKABLE_WRECK = 1360,
    MODEL_CLOUD_FAR = 2750,
    MODEL_CLOUD_NEAR = 2751,
    MODEL_MEDIUM_TURRET = 3569,
    MODEL_MEDIUM_BARREL = 3570,
    MODEL_MEDIUM_WRECK = 3571,
    MODEL_HULL = 4461,
    MODEL_HULL_DAMAGED = 4462,
    MODEL_HULL_BROKEN = 4463,
    MODEL_HATCH = 4534,
    MODEL_SMALL_BARREL = 4535,
    MODEL_SMALL_TURRET = 4536,
    MODEL_SMALL_WRECK = 4537
};

enum {
    MOOD_CALM = 0,
    MOOD_WORRIED = 1,
    MOOD_PANIC = 2
};

#define AIRCRAFT_HEALTH 400
#define FALL_HEALTH 400
#define HATCH_OPEN_ANGLE (-2730)
#define HATCH_CLOSED_ANGLE 9102
#define CRASH_END 599

#define TURN_X(a) if (a) mat_rotate_x(a)
#define TURN_Y(a) if (a) mat_rotate_y(a)
#define TURN_Z(a) if (a) mat_rotate_z(a)

Vec aircraft_nose_blast_velocity = {
    0.0f, 0.0f, -3.508772f,
};

const s32 aircraft_captain_calm_models[16] = {
    972, 984, 985, 949, 961, 962, 946, 973, 970, 971, 969, 945, 950, 947, 948, 944,
};
const s32 aircraft_captain_idle_models[16] = {
    972, 984, 985, 949, 961, 962, 946, 973, 970, 971, 969, 945, 950, 947, 948, 944,
};
const s32 aircraft_captain_worried_models[16] = {
    972, 984, 985, 949, 961, 962, 946, 973, 970, 971, 969, 945, 950, 947, 948, 944,
};
const s32 aircraft_captain_panic_models[16] = {
    972, 984, 985, 949, 961, 962, 946, 973, 970, 971, 969, 945, 950, 947, 948, 944,
};
const s32 aircraft_crew1_calm_models[16] = {
    2270, 2277, 2280, 2249, 2255, 2258, 2240, 2261, 2237, 2252, 2243, 2246, 2274, 2264, 2267, 2234,
};
const s32 aircraft_crew1_worried_models[16] = {
    2270, 2277, 2280, 2249, 2255, 2258, 2240, 2261, 2237, 2252, 2243, 2246, 2274, 2264, 2267, 2234,
};
const s32 aircraft_crew1_panic_models[16] = {
    2270, 2277, 2280, 2249, 2255, 2258, 2240, 2261, 2237, 2252, 2243, 2246, 2274, 2264, 2267, 2234,
};
const s32 aircraft_crew2_calm_models[16] = {
    2270, 2277, 2280, 2249, 2255, 2258, 2240, 2261, 2237, 2252, 2243, 2246, 2274, 2264, 2267, 2234,
};
const s32 aircraft_crew2_worried_models[16] = {
    2270, 2277, 2280, 2249, 2255, 2258, 2240, 2261, 2237, 2252, 2243, 2246, 2274, 2264, 2267, 2234,
};
const s32 aircraft_crew2_panic_models[16] = {
    2270, 2277, 2280, 2249, 2255, 2258, 2240, 2261, 2237, 2252, 2243, 2246, 2274, 2264, 2267, 2234,
};

void aircraft_crash_update(Aircraft *aircraft)
{
    Vec nose = { 0.0f, 100.0f, 333.0f };
    Vec fires[9] = {
        { 0.0f, 159.0f, -413.0f },
        { 451.0f, 171.0f, 593.0f },
        { -451.0f, 171.0f, 593.0f },
        { 725.0f, 165.0f, 707.0f },
        { -725.0f, 165.0f, 707.0f },
        { 1022.0f, 147.0f, 823.0f },
        { -1022.0f, 147.0f, 823.0f },
        { 190.0f, -120.0f, 1100.0f },
        { -190.0f, -120.0f, 1100.0f }
    };
    Vec smokes[9] = {
        { 32.0f, 193.0f, -324.0f },
        { -14.0f, 112.0f, -584.0f },
        { -87.0f, 84.0f, -493.0f },
        { -176.0f, 20.0f, -90.0f },
        { -175.0f, 40.0f, 28.0f },
        { -30.0f, 196.0f, 69.0f },
        { -117.0f, 120.0f, -81.0f },
        { -82.0f, 208.0f, -98.0f },
        { -139.0f, 109.2f, -46.4f }
    };
    Vec blasts[6] = {
        { 0.0f, -135.0f, 466.0f },
        { -405.0f, 200.0f, 325.0f },
        { -85.0f, 167.0f, 30.0f },
        { -235.0f, 171.0f, 486.0f },
        { -205.0f, 171.0f, 486.0f },
        { -22.0f, 201.0f, 496.0f }
    };
    Burst bursts[8] = {
        { { -108.0f, 82.0f, -470.0f }, { -0.6f, 0.0f, -0.6f } },
        { { -33.0f, 188.0f, -238.0f }, { 0.0f, 0.6f, -0.6f } },
        { { -72.0f, 170.0f, 68.0f }, { -0.6f, 0.6f, -0.6f } },
        { { -44.0f, 188.0f, 369.0f }, { 0.0f, 0.6f, -0.6f } },
        { { -75.0f, 170.0f, 266.0f }, { -0.6f, 0.0f, -0.6f } },
        { { -101.0f, 170.0f, 620.0f }, { 0.0f, 0.6f, -0.6f } },
        { { 0.0f, 144.0f, -495.0f }, { 0.0f, 0.0f, -1.0f } },
        { { -158.7f, 168.4f, 563.0f }, { 0.0f, 0.6f, -0.3f } }
    };
    s32 i;

    if (aircraft->crash_time % 53 == 0 && aircraft->crash_time < 350)
        camera_shake_up(30.0);
    if (aircraft->crash_time % 7 == 0 && aircraft->crash_time < 570) {
        switch (random_range(0, 2)) {
        case 0:
            sound_play(SE_WRECK_1);
            break;
        case 1:
            sound_play(SE_WRECK_2);
            break;
        case 2:
            sound_play(SE_WRECK_3);
            break;
        }
    }
    if (aircraft->crash_time % 13 == 0 && aircraft->crash_time < 570) {
        switch (random_range(0, 2)) {
        case 0:
            sound_play(SE_WRECK_4);
            break;
        case 1:
            sound_play(SE_WRECK_5);
            break;
        case 2:
            sound_play(SE_WRECK_6);
            break;
        }
    }
    if (aircraft->crash_time % 25 == 0 && aircraft->crash_time < 570)
        sound_play(SE_WRECK_7);

    if (aircraft->crash_time > 70 && aircraft->crash_time < 250) {
        for (i = 0; i < COUNT(smokes); i++) {
            f32 scale = (f32)random_range(80, 120) * 0.01;

            if ((aircraft->crash_time + i * 7) % 12 == 0)
                flipbook_create(&fires[i], &vec_zero, &vec_zero, FLIPBOOK_FIRE_CLOUD, scale * 16.0);
            if ((aircraft->crash_time + i * 7 + 6) % 12 == 0)
                flipbook_create(&smokes[i], &vec_zero, &vec_zero, FLIPBOOK_SMOKE_CLOUD, scale * 4.0);
        }
    }

    if (aircraft->crash_time > 230 && aircraft->crash_time < 550) {
        for (i = 0; i < COUNT(smokes); i++) {
            f32 scale = (f32)random_range(80, 120) * 0.01;

            if ((aircraft->crash_time + i * 7) % 12 == 0)
                flipbook_create(&smokes[i], &vec_zero, &vec_zero, FLIPBOOK_FIRE_CLOUD_SLOW, scale * 12.0);
            if ((aircraft->crash_time + i * 7 + 6) % 12 == 0)
                flipbook_create(&smokes[i], &vec_zero, &vec_zero, FLIPBOOK_SMOKE_CLOUD, scale * 3.0);
        }
    }

    if (aircraft->crash_time > 280 && aircraft->crash_time < 550) {
        for (i = 0; i < COUNT(blasts); i++) {
            f32 scale = (f32)random_range(80, 120) * 0.01;

            if ((aircraft->crash_time + i * 7) % 12 == 0)
                flipbook_create(&blasts[i], &vec_zero, &vec_zero, FLIPBOOK_FIRE_CLOUD_SLOW, scale * 10.0);
        }
    }

    switch (aircraft->crash_time) {
    case 150:
        fragment_burst_create_large(&bursts[6].position, &bursts[6].direction, 3.0);
        camera_shake_up(40.0);
        break;
    case 260:
        fragment_burst_create_large(&bursts[0].position, &bursts[0].direction, 3.0);
        camera_shake_up(40.0);
        break;
    case 360:
        fragment_burst_create_large(&bursts[1].position, &bursts[1].direction, 2.5);
        camera_shake_up(40.0);
        break;
    case 390:
        fragment_burst_create_large(&bursts[2].position, &bursts[2].direction, 2.8);
        camera_shake_up(40.0);
        break;
    case 460:
        fragment_burst_create_large(&bursts[3].position, &bursts[3].direction, 2.2);
        camera_shake_up(40.0);
        break;
    case 510:
        fragment_burst_create_large(&bursts[5].position, &bursts[5].direction, 2.9);
        camera_shake_up(40.0);
        break;
    case 530:
        fragment_burst_create_large(&bursts[7].position, &bursts[7].direction, 2.2);
        camera_shake_up(40.0);
        break;
    }

    switch (aircraft->crash_time) {
    case 1:
        ship_chain_explosion_create(-1.0);
        camera_shake_up(60.0);
        game_flags |= GAME_END_ENEMIES | GAME_END_SHOTS;
        break;
    case 45:
        valley_end_flight_start();
        sound_fade_out(240);
        break;
    case 540:
        sound_play(SE_COLLAPSE_END);
        break;
    case 550:
        flipbook_create(&nose, &aircraft_nose_blast_velocity, &vec_zero, FLIPBOOK_SPARK_FLASH, 0.6f);
        break;
    case 570:
        camera_shake_up(120.0);
        break;
    }

    aircraft->crash_time++;
    if (aircraft_fall_height < 1700.0)
        aircraft_fall_height += 2.8;
}

void aircraft_jet_flame_run(Effect *flame)
{
    s32 models[20] = {
        2545, 2546, 2547, 2548, 2549, 2550, 2551, 2552, 2553, 2554,
        2555, 2556, 2557, 2558, 2559, 2560, 2561, 2562, 2563, 2564
    };

    if (game_flags & GAME_END_VEHICLES) {
        task_delete(flame);
        return;
    }
    mat_push_unit();
    TRANSLATE(flame->position);
    mat_scale(20.0f, 20.0f, 20.0f);
    mat_rotate_y(32768);
    model_draw(models[flame->time % COUNT(models)]);
    mat_pop();
    if (!(game_flags & GAME_STOP_VEHICLES))
        flame->time++;
}

void aircraft_jet_flame_create(const Vec *place, s16 frame)
{
    Effect *flame = (Effect *)task_create_last(sizeof(Effect), aircraft_jet_flame_run);

    if (flame) {
        flame->position = *place;
        flame->time = frame;
    }
}

void aircraft_cloud_run(Effect *cloud)
{
    if ((game_flags & GAME_END_VEHICLES) || cloud->position.z > cloud->limit) {
        task_delete(cloud);
        return;
    }
    mat_push();
    mat_translate(cloud->position.x, cloud->position.y + aircraft_fall_height, cloud->position.z);
    if (cloud->model != MODEL_CLOUD_FAR)
        mat_translate(0.0f, -1000.0f, 0.0f);
    model_draw(cloud->model);
    mat_pop();
    if (!(game_flags & GAME_STOP_VEHICLES))
        cloud->position.z += cloud->speed;
}

void aircraft_cloud_create(const Vec *place, f32 speed, s32 model)
{
    Effect *cloud = (Effect *)task_create_last(sizeof(Effect), aircraft_cloud_run);

    if (cloud) {
        cloud->position = *place;
        cloud->speed = speed;
        cloud->limit = 20000.0f;
        cloud->model = model;
    }
}

void overhead_cloud_run(Effect *cloud)
{
    s32 models[8] = { 2755, 2756, 2757, 2758, 2759, 2760, 2761, 2762 };
    s32 model;

    if ((game_flags & GAME_END_EFFECTS) || cloud->rotation.x < cloud->end_angle) {
        task_delete(cloud);
        return;
    }
    if (cloud->time < 24)
        model = models[7 - cloud->time / 3];
    else if (57 - cloud->time < 24)
        model = models[(cloud->time - 33) / 3];
    else
        model = models[0];
    mat_push_unit();
    mat_translate(cloud->position.x, -25000.0f, cloud->position.z);
    TURN_Z(cloud->rotation.z);
    TURN_X(cloud->rotation.x);
    mat_translate(0.0f, cloud->position.y + 25000.0, 0.0f);
    model_draw(model);
    mat_pop();
    if (!(game_flags & GAME_STOP_EFFECTS)) {
        cloud->rotation.x -= 128;
        cloud->time++;
    }
}

void overhead_cloud_create(const Vec *place, s32 roll, f32 speed, s32 model)
{
    Effect *cloud = (Effect *)task_create_last(sizeof(Effect), overhead_cloud_run);

    if (cloud) {
        cloud->position = *place;
        cloud->speed = speed;
        cloud->rotation.x = 3584;
        cloud->rotation.z = roll;
        cloud->end_angle = -3584;
        cloud->model = model;
        cloud->time = 0;
    }
}

void aircraft_idle_run(Aircraft *aircraft)
{
    Vec unused;

    if (game_flags & GAME_END_EFFECTS)
        task_delete(aircraft);
}

void aircraft_idle_create(void)
{
    Aircraft *aircraft = (Aircraft *)task_create_last(sizeof(Aircraft), aircraft_idle_run);
    Vec unused;

    if (aircraft) {
        aircraft->time = 0;
        aircraft->round = 0;
        aircraft->mode = 0;
        aircraft->hatch_angle = HATCH_CLOSED_ANGLE;
    }
}

void aircraft_turret_draw(Prop *prop)
{
    Turret *turret = prop->task.memory;

    if (camera.position.z > 2500.0)
        return;
    if (turret->body == MODEL_SMALL_TURRET) {
        if (prop->life <= 0) {
            mat_push();
            translate(&prop->position);
            TURN_Z(prop->rotation.z);
            TURN_Y(turret->yaw);
            model_draw(turret->body);
            model_draw(turret->wreck);
            mat_pop();
        } else {
            mat_push();
            translate(&prop->position);
            TURN_Z(prop->rotation.z);
            model_draw(turret->body);
            TURN_Y(turret->yaw);
            model_draw(turret->barrel);
            mat_pop();
        }
    } else {
        if (prop->life <= 0) {
            mat_push();
            translate(&prop->position);
            TURN_Y(turret->yaw);
            model_draw(turret->wreck);
            mat_pop();
        } else {
            mat_push();
            translate(&prop->position);
            TURN_Y(turret->yaw);
            model_draw(turret->body);
            TURN_X(turret->pitch);
            model_draw(turret->barrel);
            mat_pop();
        }
    }
}

void aircraft_turret_update(Prop *prop)
{
    Turret *turret = prop->task.memory;
    Vec offset;
    Angles target;
    Angles aim;
    Vec normal;
    Vec smoke_velocity;
    Vec smoke_place;
    Vec shot_target;
    f32 distance;
    s32 blind;

    if (game_flags & GAME_END_EFFECTS) {
        prop->flags = ACTOR_REMOVE;
        return;
    }

    if (aircraft_fall_height >= 168.0)
        prop->life = 0;

    offset = camera.position;
    VEC_DEC(offset, prop->position);
    distance = FAST_SQRT(VEC_DOT(offset, offset));
    offset = prop->position;
    offset.y += turret->height;
    VEC_DEC(offset, camera.position);
    normal = offset;
    vec_to_angles(&normal, &target);
    target.x = -target.x;
    target.y += 32768;

    if (prop->life <= 0 && !turret->dead) {
        normal.x = 0.0f;
        normal.y = 1.0f;
        normal.z = 0.0f;
        smoke_velocity = normal;
        smoke_place = prop->position;
        switch (turret->body) {
        case MODEL_SMALL_TURRET:
            smoke_place.z -= 5.0;
            smoke_velocity.y = 5.0f;
            explosion_create_low(&prop->position, &normal, 2.0);
            smoke_column_create_dense(&smoke_place, &smoke_velocity, 1.1, 300);
            aircraft_armor -= 10;
            score_add(prop->player, 3000, &prop->position);
            break;
        case MODEL_MEDIUM_TURRET:
            smoke_place.z -= 10.0;
            smoke_velocity.y = 7.0f;
            explosion_create_low(&prop->position, &normal, 3.0);
            smoke_column_create_dense(&smoke_place, &smoke_velocity, 1.3, 450);
            aircraft_armor -= 20;
            score_add(prop->player, 2400, &prop->position);
            break;
        case MODEL_LARGE_TURRET:
            smoke_place.z -= 15.0;
            smoke_velocity.y = 10.0f;
            explosion_create_low(&prop->position, &normal, 5.0);
            smoke_column_create_dense(&smoke_place, &smoke_velocity, 1.5, 600);
            aircraft_armor -= 40;
            score_add(prop->player, 2000, &prop->position);
            break;
        default:
            smoke_place.z -= 10.0;
            smoke_velocity.y = 7.0f;
            explosion_create_low(&prop->position, &normal, 3.0);
            smoke_column_create_dense(&smoke_place, &smoke_velocity, 1.3, 450);
            aircraft_armor -= 20;
            break;
        }
        if (aircraft_armor < 0)
            aircraft_armor = 0;
        turret->dead = 1;
    }

    if (turret->far > distance && turret->near < distance && prop->life > 0) {
        blind = 0;
    } else {
        target.y = 0;
        target.z = 0;
        blind = 1;
    }

    if (turret->body == MODEL_SMALL_TURRET) {
        blind = -1;
        if (!turret->wait && turret->far > distance && turret->near < distance && prop->life > 0) {
            aim.x = 8192;
            aim.y = turret->yaw;
            aim.z = prop->rotation.z;
            flak_shell_create(&prop->position, &aim, 15.0, 10.0);
            turret->wait = random_range(10, 40);
            turret->shots++;
        }
        if (turret->shots > turret->burst) {
            turret->shots = 0;
            turret->wait = random_range(180, 500);
        }
    }

    if (turret->highest >= target.x && turret->lowest <= target.x) {
        turret->pitch = target.x;
    } else {
        if (target.x > turret->highest)
            turret->pitch = turret->highest;
        if (target.x < turret->lowest)
            turret->pitch = turret->lowest;
    }

    if (camera.position.y < 110.0f)
        blind = 1;
    if (target.y < 0)
        target.y += 65536;
    if (target.y > 65535)
        target.y -= 65536;

    if ((turret->turn_speed * 2 + turret->yaw > target.y && turret->yaw - turret->turn_speed * 2 < target.y)
        || (turret->turn_speed * 2 + turret->yaw > 65536
            && ((turret->yaw - turret->turn_speed * 2 < target.y && target.y <= 65536)
                || (turret->turn_speed * 2 + turret->yaw - 65536 > target.y && target.y >= 0)))) {
        if (!turret->wait && !blind) {
            shot_target = player_position;
            shot_target.y += 60.0;
            shot_create(&shot_target, &prop->position, &vec_zero, SHOT_SHELL, 0);
            turret->wait = 45;
            turret->shots++;
        }
        if (turret->shots > turret->burst) {
            turret->wait = 250;
            turret->shots = 0;
        }
    } else {
        if ((turret->yaw <= 32768 && turret->yaw < target.y && turret->yaw + 32768 > target.y)
            || (turret->yaw > 32768 && (turret->yaw < target.y || turret->yaw - 32768 > target.y)))
            turret->yaw += turret->turn_speed;
        else
            turret->yaw -= turret->turn_speed;
        if (turret->yaw < 0)
            turret->yaw += 65536;
        if (turret->yaw > 65535)
            turret->yaw -= 65536;
    }

    turret->time++;
    turret->time_total++;
    if (turret->wait)
        turret->wait--;
}

void aircraft_large_turret_start(Prop *prop)
{
    Turret *turret = prop->task.memory = heap_alloc(sizeof(Turret));

    if (turret) {
        turret->next = 0;
        turret->turn_speed = 364;
        turret->burst = 4;
        turret->pitch = 0;
        turret->yaw = 32768;
        turret->highest = 5461;
        turret->lowest = 0;
        turret->height = 24.3f;
        turret->far = 1500.0f;
        turret->near = 300.0f;
        turret->body = MODEL_LARGE_TURRET;
        turret->barrel = MODEL_LARGE_BARREL;
        turret->wreck = MODEL_LARGE_WRECK;
        turret->wait = 0;
        turret->shots = 0;
        turret->time = 0;
        turret->time_total = 0;
        turret->dead = 0;
    }
}

void aircraft_medium_turret_start(Prop *prop)
{
    Turret *turret = prop->task.memory = heap_alloc(sizeof(Turret));

    if (turret) {
        turret->next = 0;
        turret->turn_speed = 1092;
        turret->burst = 6;
        turret->pitch = 0;
        turret->yaw = 0;
        turret->highest = 9102;
        turret->lowest = 2912;
        turret->height = 9.35f;
        turret->far = 1000.0f;
        turret->near = 50.0f;
        turret->body = MODEL_MEDIUM_TURRET;
        turret->barrel = MODEL_MEDIUM_BARREL;
        turret->wreck = MODEL_MEDIUM_WRECK;
        turret->wait = 0;
        turret->shots = 0;
        turret->time = 0;
        turret->time_total = 0;
        turret->dead = 0;
    }
}

void aircraft_small_turret_start(Prop *prop)
{
    Turret *turret = prop->task.memory = heap_alloc(sizeof(Turret));

    if (turret) {
        turret->next = 0;
        turret->turn_speed = 1820;
        turret->burst = 5;
        turret->pitch = 0;
        turret->yaw = 0;
        turret->highest = 8192;
        turret->lowest = 8192;
        turret->height = 0.0f;
        turret->far = 1500.0f;
        turret->near = 10.0f;
        turret->body = MODEL_SMALL_TURRET;
        turret->barrel = MODEL_SMALL_BARREL;
        turret->wreck = MODEL_SMALL_WRECK;
        turret->wait = 0;
        turret->shots = 0;
        turret->time = 0;
        turret->time_total = 0;
        turret->dead = 0;
    }
}

void aircraft_breakable_update(Prop *prop)
{
    if (prop->life == 0) {
        prop->life--;
        explosion_create(&prop->position, &prop->velocity, 1.0);
        blast_create(&prop->position, 12, 60.0f, 100.0f, prop->player);
        score_add(prop->player, 100, &prop->position);
    }
}

void aircraft_breakable_draw(Prop *prop)
{
    if (prop->life <= 0) {
        mat_push();
        translate(&prop->position);
        TURN_Z(prop->rotation.z);
        TURN_X(prop->rotation.x);
        TURN_Y(prop->rotation.y);
        model_draw(MODEL_BREAKABLE_WRECK);
        mat_pop();
    } else {
        mat_push();
        translate(&prop->position);
        TURN_Z(prop->rotation.z);
        TURN_X(prop->rotation.x);
        TURN_Y(prop->rotation.y);
        model_draw(MODEL_BREAKABLE);
        mat_pop();
    }
}

/* The health above the level at which the aircraft falls. */
static __inline__ s32 health_left(s32 fall_health)
{
    return aircraft_armor - fall_health + aircraft_core_health;
}

void aircraft_hatch_set(s32 open)
{
    aircraft_hatch_open = open;
}

const MotionData *aircraft_captain_motions[] = {
    aircraft_captain_motion_0, aircraft_captain_motion_1, aircraft_captain_motion_2, aircraft_captain_motion_3,
};
const s32 *aircraft_captain_models[] = {
    aircraft_captain_calm_models, aircraft_captain_idle_models,
    aircraft_captain_worried_models, aircraft_captain_panic_models,
};
const MotionData *aircraft_crew1_motions[] = {
    aircraft_crew1_motion_0, aircraft_crew1_motion_1, aircraft_crew1_motion_2,
};
const s32 *aircraft_crew1_models[] = {
    aircraft_crew1_calm_models, aircraft_crew1_worried_models, aircraft_crew1_panic_models,
};
const MotionData *aircraft_crew2_motions[] = {
    aircraft_crew2_motion_0, aircraft_crew2_motion_1, aircraft_crew2_motion_2,
};
const s32 *aircraft_crew2_models[] = {
    aircraft_crew2_calm_models, aircraft_crew2_worried_models, aircraft_crew2_panic_models,
};

void aircraft_draw(Vehicle *vehicle)
{
    Aircraft *aircraft = vehicle->task.memory;
    s32 i;

    if (!aircraft)
        return;
    if (aircraft->crash_time >= CRASH_END && aircraft->crash_time < 780) {
        game_flags |= GAME_END_EFFECTS;
        plane_scroll(0, 0, 0);
        plane_scroll(2, 0, 0);
        cover_draw(1);
        plane_pair_set_color(4, 127, 127, 127);
    }
    if (aircraft->crash_time >= CRASH_END) {
        fog_locked = 1;
        layer_set_fog(255, 255, 255, 1.0f, 255, 0);
    }

    aircraft_propellers_draw();
    if (health_left(FALL_HEALTH) > 300)
        model_draw(MODEL_HULL);
    else if (health_left(FALL_HEALTH) > 200)
        model_draw(MODEL_HULL_DAMAGED);
    else
        model_draw(MODEL_HULL_BROKEN);

    mat_push();
    mat_translate(0.0f, -180.0f, 1217.0f);
    TURN_X(aircraft_hatch_angle);
    model_draw(MODEL_HATCH);
    mat_pop();

    mat_push_unit();
    mat_translate(camera.position.x, aircraft_fall_height, camera.position.z);
    model_draw_address(0x60A78);
    mat_pop();

    if (camera.position.z < -500.0 && camera.position.z > -800.0 && frame_count > 1
        && aircraft->crash_time == 0 && !(game_flags & GAME_HIDE_ENEMIES)) {
        if (aircraft->captain_frame == 0.0) {
            aircraft->captain_motion = 0;
            if (aircraft_crew_mood == MOOD_CALM) {
                if (random_range(0, 5) == 0)
                    aircraft->captain_motion = 1;
            } else if (aircraft_crew_mood == MOOD_WORRIED)
                aircraft->captain_motion = 2;
            else
                aircraft->captain_motion = 3;
        }

        for (i = 0; i < 2; i++) {
            if (aircraft->crew_frames[i] == 0.0) {
                aircraft->crew_motions[i] = 0;
                if (aircraft_crew_mood == MOOD_CALM)
                    aircraft->crew_motions[i] = 0;
                else if (aircraft_crew_mood == MOOD_WORRIED)
                    aircraft->crew_motions[i] = 1;
                else
                    aircraft->crew_motions[i] = 2;
            }
        }

        rom_bank_select(BANK_OTHER_DATA);
        aircraft->captain_frame = motion_draw_models(aircraft_captain_models[aircraft->captain_motion],
            aircraft_captain_motions[aircraft->captain_motion], aircraft->captain_frame, 1.0f);
        aircraft->crew_frames[0] = motion_draw_models(aircraft_crew1_models[aircraft->crew_motions[0]],
            aircraft_crew1_motions[aircraft->crew_motions[0]], aircraft->captain_frame, 1.0f);
        aircraft->crew_frames[1] = motion_draw_models(aircraft_crew2_models[aircraft->crew_motions[1]],
            aircraft_crew2_motions[aircraft->crew_motions[1]], aircraft->captain_frame, 1.0f);
    }

    if (aircraft->crash_time < 30 && !(game_flags & GAME_STOP_EFFECTS))
        boss_gauge_draw(5, 38, 50, AIRCRAFT_HEALTH, aircraft_shown_health);
}

void aircraft_update(Vehicle *vehicle)
{
    Aircraft *aircraft = vehicle->task.memory;
    Vec place;
    s32 i;

    if (aircraft) {
        if (aircraft_hatch_open)
            aircraft_hatch_angle -= 66;
        else
            aircraft_hatch_angle += 66;
        if (aircraft_hatch_angle > HATCH_CLOSED_ANGLE)
            aircraft_hatch_angle = HATCH_CLOSED_ANGLE;
        if (aircraft_hatch_angle < HATCH_OPEN_ANGLE)
            aircraft_hatch_angle = HATCH_OPEN_ANGLE;

        vehicle->rotation.x = aircraft_hatch_angle;
        vehicle->position.x = 0.0f;
        vehicle->position.y = -180.0f;
        vehicle->position.z = 1217.0f;

        if (aircraft->time == 0) {
            for (i = -4; i <= 4; i++) {
                place.x = (f32)i * 4000.0;
                place.y = 0.0f;
                place.z = -15000.0f;
                aircraft_cloud_create(&place, 50.0f, MODEL_CLOUD_FAR);
            }
        }
        if (aircraft_fall_height < 56.0 && aircraft->time % 20 == 0) {
            for (i = -4; i <= 4; i++) {
                place.x = (f32)i * 4000.0;
                place.y = 0.0f;
                place.z = -15000.0f;
                aircraft_cloud_create(&place, 200.0f, MODEL_CLOUD_NEAR);
            }
        }

        if (aircraft->time % 4 == random_range(0, 4) && health_left(FALL_HEALTH) > 0) {
            s32 models[3] = { 2754, 2763, 2764 };

            place.x = camera.position.x;
            place.y = random_range(2000, 3000) + camera.position.y;
            place.z = camera.position.z;
            overhead_cloud_create(&place, random_range(-4096, 4096), 300.0f,
                models[aircraft->time % COUNT(models) - 1]);
        }

        if (health_left(FALL_HEALTH) <= 0)
            aircraft_crash_update(aircraft);
        if (health_left(FALL_HEALTH) < aircraft_shown_health)
            aircraft_shown_health--;

        aircraft->time++;
        if (aircraft->time >= 80.0) {
            aircraft->time = 0;
            aircraft->round++;
            if (aircraft->round > 3 && random_range(0, 5) == 0) {
                aircraft->round = 0;
                aircraft->mode = random_range(-4, 2);
            }
        }
    }
}

Vehicle *aircraft_start(Vehicle *vehicle)
{
    s32 i, j;
    Vec place;
    Aircraft *aircraft = vehicle->task.memory = heap_alloc(sizeof(Aircraft));

    if (aircraft) {
        aircraft->next = 0;
        aircraft->time = 0;
        aircraft->round = 0;
        aircraft->mode = 0;
        aircraft->captain_motion = 0;
        aircraft->captain_frame = 0.0f;
        aircraft->crew_motions[0] = 0;
        aircraft->crew_motions[1] = 0;
        aircraft->crew_frames[0] = 0.0f;
        aircraft->crew_frames[1] = 0.0f;
        aircraft->crash_time = 0;
        aircraft->hatch_angle = HATCH_CLOSED_ANGLE;

        aircraft_hatch_open = 0;
        aircraft_armor = AIRCRAFT_HEALTH;
        aircraft_core_health = AIRCRAFT_HEALTH;
        aircraft_shown_health = AIRCRAFT_HEALTH;
        aircraft_crew_mood = MOOD_CALM;
        aircraft_fall_height = 0.0f;
    }
    for (i = -4; i < 5; i++) {
        for (j = 1; j < 10; j++) {
            place.x = (f32)i * 4000.0;
            place.y = 0.0f;
            place.z = (f32)j * 4000.0 + -15000.0;
            aircraft_cloud_create(&place, 200.0f, MODEL_CLOUD_NEAR);
            aircraft_cloud_create(&place, 50.0f, MODEL_CLOUD_FAR);
        }
    }
    for (i = 0; i < 3; i++) {
        Vec flames[3] = {
            { 0.0f, 91.77f, -1747.48f },
            { 195.53f, -126.08f, -1617.7f },
            { -198.53f, -126.08f, -1617.7f }
        };

        aircraft_jet_flame_create(&flames[i], random_range(0, 20));
    }
    boss_gauge_reset_wait(1);
    return vehicle;
}

void aircraft_core_check(Vehicle *core)
{
    if (aircraft_core_health != core->health)
        score_add(core->player, 10, &core->position);
    aircraft_core_health = core->health;
}

void aircraft_crew_mood_update(void)
{
    if (health_left(FALL_HEALTH) < 300)
        aircraft_crew_mood = MOOD_WORRIED;
    if (health_left(FALL_HEALTH) < 100)
        aircraft_crew_mood = MOOD_PANIC;
}
