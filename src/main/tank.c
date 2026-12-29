#include "translate.h"
#include "fast_sqrt.h"
#include "vehicle.h"
#include "camera.h"
#include "heap.h"
#include "task.h"
#include "game.h"
#include "path.h"
#include "ai.h"
#include "draw.h"
#include "effect.h"
#include "player.h"
#include "shot.h"
#include "sound.h"
#include "vector.h"

typedef struct {
    struct Memory *next;
    f32 time;
    const MotionData *motion;
    s32 *models;
    u8 pad[8];
} MovingModel;

typedef struct {
    struct Memory *next;
    s32 body;
    s32 left_track;
    s32 right_track;
    s32 shadow;
    s32 wreck;
    Vehicle *turret;
    Vehicle *gun;
    Angles16 rotation;
    f32 speed;
    f32 track_speed;
    Vec spare_place;
    f32 spare_heights[4];
    s32 spare_state;
    s32 state;
    u32 left_turn;
    u32 right_turn;
    s32 sound;
    const s32 *left_tracks;
    const s32 *right_tracks;
    s32 count;
    f32 time;
    f32 rate;
    f32 end_time;
    const MotionData *motion;
    const ShapeMap *map;
    const MeshFace *mesh;
    s32 (*end)(void);
} Tank;

typedef struct {
    struct Memory *next;
    s32 model;
    Vehicle *gun;
    Vehicle *tank;
    Vec place;
    Angles16 rotation;
    s16 goal;
    s16 speed;
    s16 state;
    Vec velocity;
    Angles16 spin;
    s32 moving;
} TankTurret;

typedef struct {
    struct Memory *next;
    s32 model;
    Vehicle *turret;
    Vec place;
    Vec muzzle;
    Angles16 rotation;
    s16 goal;
    s16 speed;
    s16 state;
    Vec velocity;
    Angles16 spin;
    s16 delay;
    f32 length;
    u32 time;
    s32 second_shot;
    s32 fire;
    s32 moving;
} TankGun;

typedef struct {
    struct Memory *next;
    s32 body;
    s32 middle;
    s32 far;
    s32 glass;
    s32 front_wheel;
    s32 rear_wheel;
    Vec front_place;
    Vec rear_place;
    Vec velocity;
    u8 pad[10];
    Angles16 spin;
    s32 turn;
    u16 state;
    u16 timer;
    u16 kind;
    const ShapeMap *map;
    const MeshFace *mesh;
} Car;

static const Vec tank_zero_vector = { 0.0f, 0.0f, 0.0f };

extern s32 view_has_point_or_near();
extern void model_draw_prop(s32);
extern void shard_create();

void tank_gun_fire(Vehicle *vehicle);
void tank_gun_aim(Vehicle *vehicle);
void tank_gun_blow_off(Vehicle *vehicle);
void tank_turret_aim(Vehicle *vehicle);
void tank_turret_blow_off(Vehicle *vehicle);

#define FIRE_DELAY 40

enum {
    PART_FIXED = 0,
    PART_GONE = 100
};

enum {
    TANK_DRIVING,
    TANK_WRECKED,
    TANK_GONE = 600
};

void moving_model_update(Vehicle *vehicle)
{
    vehicle->position.z += 0.5f;
    if (vehicle->position.z >= 3000.0f)
        vehicle->position.z = 0.0f;
}

void moving_model_draw(Vehicle *vehicle)
{
    f32 x = (camera.position.x - vehicle->position.x) * camera_direction.x;
    f32 y = (camera.position.y - vehicle->position.y) * camera_direction.y;
    f32 z = (camera.position.z - vehicle->position.z) * camera_direction.z;
    f32 ahead = x + y + z;
    f32 distance;
    MovingModel *model;

    if (ahead < 0.0f) {
        distance = x * x + y * y + z * z;
        if (ahead * ahead > distance * (0.97f * 0.97)) {
            model = vehicle->task.memory;
            mat_push();
            if (distance < SQUARE(300.0f)) {
                TRANSLATE(vehicle->position);
                model->time = motion_draw_models(model->models, model->motion, model->time, 1.0f);
            } else {
                TRANSLATE(vehicle->position);
            }
            mat_pop();
        }
    }
}

Vehicle *moving_model_setup(Vehicle *vehicle, const MotionData *motion, s32 *models)
{
    MovingModel *model;

    model = heap_alloc(sizeof(MovingModel));
    model->next = 0;
    vehicle->task.memory = model;
    model->time = 0.0f;
    model->motion = motion;
    model->models = models;
    return vehicle;
}

void tank_part_smoke(Vehicle *vehicle, u32 time)
{
    static const Vec points[8] = {
        { 0.0f, 0.0f, 0.0f },
        { 10.0f, 10.0f, 10.0f },
        { -10.0f, -10.0f, -10.0f },
        { 10.0f, -10.0f, 10.0f },
        { -10.0f, -10.0f, 10.0f },
        { 10.0f, -10.0f, -10.0f },
        { -10.0f, -10.0f, 10.0f },
        { 10.0f, -10.0f, -10.0f }
    };
    s32 step = time & 7;
    s32 i;
    s32 shift;
    Vec point;

    if (step == 1) {
        i = time >> 2 & 7;
        VEC_ADD(point, vehicle->position, points[i]);
        flipbook_create(&point, &vec_zero, &vec_zero, FLIPBOOK_EXPLOSION, (s32)point.y % 3 + 5.0);
    }
    if (step == 4 || step == 7) {
        i = time >> 2;
        shift = step + 2;
        i = i + shift & 7;
        VEC_ADD(point, vehicle->position, points[i]);
        flipbook_create(&point, &vec_zero, &vec_zero, FLIPBOOK_EXPLOSION_FIRE, (s32)point.y % 3 + 2.5);
    }
}

void tank_gun_update(Vehicle *vehicle)
{
    TankGun *gun = vehicle->task.memory;

    switch (gun->state) {
    case PART_FIXED: {
        Vec angle;
        Vec old_muzzle;

        old_muzzle = gun->muzzle;
        VEHICLE_ENTER(gun->turret);
        TRANSLATE(gun->place);
        mat_apply_xyz(0.0f, 0.0f, 0.0f, &vehicle->position.x, &vehicle->position.y, &vehicle->position.z);
        mat_turn_x(gun->rotation.x);
        mat_apply_xyz(0.0f, 0.0f, gun->length, &gun->muzzle.x, &gun->muzzle.y, &gun->muzzle.z);

        if (gun->moving) {
            gun->speed += 18;
            if (gun->speed >= 54)
                gun->speed = 54;
            if (gun->rotation.x < gun->goal) {
                gun->rotation.x += gun->speed;
                if (gun->rotation.x > gun->goal) {
                    gun->rotation.x = gun->goal;
                    tank_gun_fire(vehicle);
                    gun->moving = 0;
                }
            } else if (gun->rotation.x > gun->goal) {
                gun->rotation.x -= gun->speed;
                if (gun->rotation.x < gun->goal) {
                    gun->rotation.x = gun->goal;
                    tank_gun_fire(vehicle);
                    gun->moving = 0;
                }
            } else {
                tank_gun_fire(vehicle);
                gun->moving = 0;
            }
        }

        mat_unit();
        MAT_TURN(gun->turret->rotation);
        mat_turn_x(gun->rotation.x);
        mat_to_zyx_radians(0, &angle);
        vehicle->rotation.x = TO_ANGLE(angle.x);
        vehicle->rotation.y = TO_ANGLE(angle.y);
        vehicle->rotation.z = TO_ANGLE(angle.z);
        mat_pop();

        if (gun->delay) {
            gun->delay--;
            if (gun->delay == 16)
                gun->fire = 1;
            target_mark_time_draw(&vehicle->position, gun->delay, FIRE_DELAY);
        }
        if (gun->fire && player_safe_time == 0) {
            Vec way;
            s32 far = 0;

            mat_push();
            VEC_SUB(way, player_position, gun->muzzle);
            if (VEC_DOT(way, way) > SQUARE(1000.0f))
                far = -1;
            VEC_SUB(way, gun->muzzle, old_muzzle);
            shot_create(&player_position, &gun->muzzle, &way, SHOT_SHELL, far);
            sound_play(SE_TANK_SHOT);
            if (gun->time >= 3000)
                gun->second_shot = random_range(0, 5) + 10;
            mat_pop();
        }
        if (gun->second_shot) {
            Vec way;

            VEC_SUB(way, gun->muzzle, old_muzzle);
            if (--gun->second_shot == 0)
                shot_create(&player_position, &gun->muzzle, &way, SHOT_SHELL, 0);
        }
        gun->fire = 0;
        gun->time++;
        break;
    }

    case PART_GONE:
        vehicle_mark_removed(vehicle);
        break;

    default:
        VEC_INC(vehicle->position, gun->velocity);
        VEC_INC(vehicle->rotation, gun->spin);
        gun->velocity.y += VEHICLE_GRAVITY * FRAME_SECONDS * FRAME_SECONDS;
        gun->velocity.x *= 0.98f;
        gun->velocity.y *= 0.98f;
        gun->state++;
        break;
    }
}

void tank_gun_draw(Vehicle *vehicle)
{
    TankGun *gun = vehicle->task.memory;

    if (view_has_point_or_near(&vehicle->position, -0.7, 500)) {
        VEHICLE_ENTER(vehicle);
        model_draw_prop(gun->model);
        mat_pop();
    }
}

void tank_gun_start(Vehicle *vehicle)
{
    TankGun *gun;

    gun = heap_alloc(sizeof(TankGun));
    gun->next = 0;
    vehicle->task.memory = gun;
}

void tank_gun_stop(Vehicle *vehicle)
{
}

void tank_gun_setup(Vehicle *vehicle, s32 model, Vehicle *turret, f32 length)
{
    TankGun *gun = vehicle->task.memory;

    gun->model = model;
    gun->turret = turret;
    gun->place.x = vehicle->position.x;
    gun->place.y = vehicle->position.y;
    gun->place.z = vehicle->position.z;
    gun->rotation.x = vehicle->rotation.x;
    gun->rotation.y = vehicle->rotation.y;
    gun->rotation.z = vehicle->rotation.z;
    gun->length = length;
    gun->delay = 0;
    gun->moving = 0;
    gun->fire = 0;
    gun->state = PART_FIXED;
    gun->speed = 0;
    gun->goal = 0;
    gun->second_shot = 0;
    gun->time = 0;
}

void tank_gun_fire(Vehicle *vehicle)
{
    TankGun *gun;
    f32 x, y, z;

    if (vehicle) {
        gun = vehicle->task.memory;
        x = player_position.x - vehicle->position.x;
        y = player_position.y - vehicle->position.y;
        z = player_position.z - vehicle->position.z;
        x = x * x + y * y + z * z;
        if (x >= SQUARE(100.0f) && x < 2000000.0f)
            gun->delay = FIRE_DELAY;
    }
}

void tank_gun_aim(Vehicle *vehicle)
{
    TankGun *gun = vehicle->task.memory;
    TankTurret *turret = gun->turret->task.memory;
    f32 dx = player_position.x - vehicle->position.x;
    f32 dy = player_position.y - vehicle->position.y;
    f32 dz = player_position.z - vehicle->position.z;

    gun->goal = atan2_angle(dy, FAST_SQRT(dx * dx + dz * dz)) - turret->rotation.x;
    gun->goal = MAX(gun->goal, -2730);
    gun->goal = MIN(3640, gun->goal);
    gun->moving = 1;
}

#define TWIST(range, limit) (float_modulo(range, limit) * 32768.0 / 180.0)

void tank_gun_blow_off(Vehicle *vehicle)
{
    TankGun *gun;
    TankTurret *turret;
    Tank *tank;
    f32 distance;

    if (vehicle) {
        vehicle->health = 0;
        gun = vehicle->task.memory;
        turret = gun->turret->task.memory;
        tank = turret->tank->task.memory;
        tank->gun = 0;
        turret->gun = 0;
        gun->velocity.x = vehicle->position.x - player_position.x;
        gun->velocity.z = vehicle->position.z - player_position.z;
        distance = square_root(SQUARE(gun->velocity.x) + SQUARE(gun->velocity.z));
        gun->velocity.x = -gun->velocity.x * (5000.0f - distance) / 900000.0f;
        gun->velocity.z = -gun->velocity.z * (5000.0f - distance) / 900000.0f;
        gun->velocity.y = 3.0f;
        gun->spin.x = TWIST(vehicle->position.x, 2.5f);
        gun->spin.y = TWIST(vehicle->position.y, 2.5f);
        gun->spin.z = TWIST(vehicle->position.z, 1.0f);
        gun->state++;
    }
}

void tank_turret_update(Vehicle *vehicle)
{
    TankTurret *turret = vehicle->task.memory;

    switch (turret->state) {
    case PART_FIXED: {
        Vec angle;

        if (vehicle->health <= 0) {
            tank_turret_blow_off(vehicle);
            return;
        }
        VEHICLE_ENTER(turret->tank);
        mat_apply_xyz(turret->place.x, turret->place.y, turret->place.z,
            &vehicle->position.x, &vehicle->position.y, &vehicle->position.z);

        if (turret->moving) {
            turret->speed += 18;
            if (turret->speed >= 364)
                turret->speed = 364;
            if (turret->rotation.y < turret->goal) {
                turret->rotation.y += turret->speed;
                if (turret->rotation.y > turret->goal) {
                    turret->rotation.y = turret->goal;
                    tank_gun_aim(turret->gun);
                    turret->moving = 0;
                }
            } else if (turret->rotation.y > turret->goal) {
                turret->rotation.y -= turret->speed;
                if (turret->rotation.y < turret->goal) {
                    turret->rotation.y = turret->goal;
                    tank_gun_aim(turret->gun);
                    turret->moving = 0;
                }
            } else {
                tank_gun_aim(turret->gun);
                turret->moving = 0;
            }
        }

        mat_unit();
        MAT_TURN(turret->tank->rotation);
        mat_turn_y(turret->rotation.y);
        mat_to_zyx_radians(0, &angle);
        vehicle->rotation.x = TO_ANGLE(angle.x);
        vehicle->rotation.y = TO_ANGLE(angle.y);
        vehicle->rotation.z = TO_ANGLE(angle.z);
        mat_pop();
        break;
    }

    case PART_GONE:
        vehicle_mark_removed(vehicle);
        break;

    default:
        VEC_INC(vehicle->position, turret->velocity);
        VEC_INC(vehicle->rotation, turret->spin);
        turret->velocity.y += VEHICLE_GRAVITY * FRAME_SECONDS * FRAME_SECONDS;
        turret->velocity.x *= 0.97f;
        turret->velocity.y *= 0.97f;
        tank_part_smoke(vehicle, turret->state);
        turret->state++;
        break;
    }
}

void tank_turret_draw(Vehicle *vehicle)
{
    TankTurret *turret = vehicle->task.memory;

    if (view_has_point_or_near(&vehicle->position, -0.6, 500)) {
        VEHICLE_ENTER(vehicle);
        model_draw_prop(turret->model);
        mat_pop();
    }
}

void tank_turret_start(Vehicle *vehicle)
{
    TankTurret *turret;

    turret = heap_alloc(sizeof(TankTurret));
    turret->next = 0;
    vehicle->task.memory = turret;
}

void tank_turret_stop(Vehicle *vehicle)
{
}

void tank_turret_setup(Vehicle *vehicle, s32 model, Vehicle *gun, Vehicle *tank)
{
    TankTurret *turret = vehicle->task.memory;

    turret->model = model;
    turret->gun = gun;
    turret->tank = tank;
    turret->place.x = vehicle->position.x;
    turret->place.y = vehicle->position.y;
    turret->place.z = vehicle->position.z;
    turret->rotation.x = vehicle->rotation.x;
    turret->rotation.y = vehicle->rotation.y;
    turret->rotation.z = vehicle->rotation.z;
    turret->moving = 0;
    turret->state = PART_FIXED;
    turret->speed = 0;
    turret->goal = 0;
}

void tank_turret_aim(Vehicle *vehicle)
{
    TankTurret *turret;
    Vec way;

    if (vehicle) {
        turret = vehicle->task.memory;
        way.x = player_position.x - vehicle->position.x;
        way.z = player_position.z - vehicle->position.z;
        turret->goal = atan2_angle(-way.x, way.z) - turret->tank->rotation.y;
        turret->speed = 0;
        turret->moving = 1;
    }
}

void tank_turret_blow_off(Vehicle *vehicle)
{
    TankTurret *turret;
    Tank *tank;
    f32 distance;
    Angles spin;

    if (vehicle) {
        vehicle->health = 0;
        turret = vehicle->task.memory;
        tank = turret->tank->task.memory;
        tank->turret = 0;

        turret->velocity.x = vehicle->position.x - player_position.x;
        turret->velocity.z = vehicle->position.z - player_position.z;
        distance = square_root(SQUARE(turret->velocity.x) + SQUARE(turret->velocity.z));
        turret->velocity.x = -turret->velocity.x * (5000.0f - distance) / 1000000.0f;
        turret->velocity.z = -turret->velocity.z * (5000.0f - distance) / 1000000.0f;
        turret->velocity.y = 2.8f;

        spin.x = -(s32)TWIST(vehicle->position.x, 2.0f);
        spin.y = TWIST(vehicle->position.y, 2.0f);
        spin.z = -(s32)TWIST(vehicle->position.z, 1.0f);
        turret->spin.x = spin.x;
        turret->spin.y = spin.y;
        turret->spin.z = spin.z;

        tank_gun_blow_off(turret->gun);
        shard_create(&vehicle->position, &vehicle->rotation, &turret->velocity, &spin, turret->model, 100, 1);
        vehicle_mark_removed(vehicle);
    }
}

Vec tank_up_vector = {
    0.0f, 1.0f, 0.0f,
};

void tank_update(Vehicle *vehicle)
{
    static const Vec corners[4] = {
        { -24.0f, 0.0f, 47.5f },
        { 24.0f, 0.0f, 47.5f },
        { -24.0f, 0.0f, -52.5f },
        { 24.0f, 0.0f, -52.5f }
    };
    static const f32 unused_pair[2] = { 15.0f, -5.0f };
    Tank *tank = vehicle->task.memory;
    f32 distance;
    f32 unused[4][4];

    distance = vec_distance(&player_position, &vehicle->position);
    switch (tank->state) {
    case TANK_DRIVING:
        if (tank->turret->health < vehicle->health)
            vehicle->health = tank->turret->health;
        if (tank->gun->health < vehicle->health)
            vehicle->health = tank->gun->health;
        tank->turret->health = vehicle->health;
        tank->gun->health = vehicle->health;

        if (vehicle->health <= 0) {
            s32 time;

            if (tank->sound == ENGINE_ON)
                sound_play(SE_TANK_STOP);
            tank_turret_blow_off(tank->turret);
            tank->state++;
            explosion_large_create(&vehicle->position, 3.0f);
            sound_play(SE_TANK_STOP);
            sound_play(SE_TANK_EXPLOSION);
            time = stage_number == STAGE_VALLEY_OF_FIRE ? 180 : 1800;
            smoke_column_create(&vehicle->position, &tank_up_vector,
                (f32)random_range(0, 100) / 500.0 + 1.2, time);
            score_add(vehicle->player, 4000, &vehicle->position);
            player_hits_add(vehicle->player);
        } else {
            Vec old_position;
            Vec scale;
            Angles16 rotation;
            f32 time;

            old_position.x = vehicle->position.x;
            old_position.y = vehicle->position.y;
            old_position.z = vehicle->position.z;
            time = motion_read_object_smooth(tank->motion, tank->time, tank->rate, &vehicle->position,
                &rotation, &scale);
            vehicle->rotation.x = rotation.x;
            vehicle->rotation.y = rotation.y;
            vehicle->rotation.z = rotation.z;
            tank->track_speed = tank->speed = vec_distance(&old_position, &vehicle->position);
            if (tank->time < time && time < tank->end_time)
                tank->time = time;

            if (tank->left_tracks) {
                f32 left, right, rate;
                s32 frame;

                left = right = 1.0f;
                frame = (tank->left_turn >> 16) & 15;
                if (tank->left_tracks[frame] == 0) {
                    tank->left_turn &= 0xFFFF;
                    frame = 0;
                }
                tank->left_track = tank->left_tracks[frame];
                frame = (tank->right_turn >> 16) & 15;
                if (tank->right_tracks[frame] == 0) {
                    tank->right_turn &= 0xFFFF;
                    frame = 0;
                }
                tank->right_track = tank->right_tracks[frame];

                rate = tank->track_speed / 1.5f;
                left *= rate;
                right *= rate;
                tank->left_turn += (s32)(left * 65536.0f);
                tank->right_turn += (s32)(right * 65536.0f);
            }

            tank->count++;
            if ((tank->count & 63) == 0)
                tank_turret_aim(tank->turret);

            if (!(tank->sound & ENGINE_ON)) {
                if (distance < 300.0f) {
                    sound_play(SE_TANK_DRIVE);
                    tank->sound = ENGINE_ON;
                }
            } else if (!(tank->sound & ENGINE_OFF)) {
                if (distance > 400.0f) {
                    sound_play(SE_TANK_STOP);
                    tank->sound |= ENGINE_OFF;
                }
            }
        }
        break;

    case TANK_WRECKED:
        heap_free(vehicle->map);
        heap_free(vehicle->mesh);
        vehicle->map = tank->map;
        vehicle->mesh = tank->mesh;
        if (tank->end && tank->end())
            vehicle_mark_removed(vehicle);
        if (stage_number == STAGE_VALLEY_OF_FIRE)
            tank->state++;
        break;

    case TANK_GONE:
        vehicle_mark_removed(vehicle);
        break;

    default:
        tank->state++;
        break;
    }
}

void tank_draw(Vehicle *vehicle)
{
    Tank *tank = vehicle->task.memory;

    if (view_has_point_or_near(&vehicle->position, -0.5, 500)) {
        VEHICLE_ENTER(vehicle);
        if (tank->state == TANK_DRIVING) {
            model_draw_prop(tank->body);
            if (tank->left_track) {
                model_draw_prop(tank->left_track);
                model_draw_prop(tank->right_track);
            }
        } else {
            model_draw_prop(tank->wreck);
        }
        mat_pop();

        mat_push();
        mat_translate(vehicle->position.x, 1.0f, vehicle->position.z);
        MAT_TURN(vehicle->rotation);
        model_draw(tank->shadow);
        mat_pop();
    }
}

void tank_start(Vehicle *vehicle)
{
    Tank *tank;

    tank = heap_alloc(sizeof(Tank));
    tank->next = 0;
    vehicle->task.memory = tank;
}

void tank_stop(Vehicle *vehicle)
{
}

Vehicle *tank_setup(Vehicle *vehicle, s32 body, s32 shadow, s32 wreck, const s32 *left_tracks,
    const s32 *right_tracks, Vehicle *turret, Vehicle *gun, s32 unused, const MotionData *motion,
    const ShapeMap *map, const MeshFace *mesh, f32 rate, s32 (*end)(void))
{
    Tank *tank = vehicle->task.memory;
    s32 i;
    Vec scale;
    Angles16 rotation;

    motion_read_object_smooth(motion, 0.0f, 1.0f, &vehicle->position, &rotation, &scale);
    vehicle->rotation.x = rotation.x;
    vehicle->rotation.y = rotation.y;
    vehicle->rotation.z = rotation.z;

    tank->body = body;
    tank->shadow = shadow;
    tank->wreck = wreck;
    tank->spare_place = tank_zero_vector;
    for (i = 0; i < 4; i++)
        tank->spare_heights[i] = 0.0f;
    tank->turret = turret;
    tank->gun = gun;
    tank->rotation.x = vehicle->rotation.x;
    tank->rotation.y = vehicle->rotation.y;
    tank->rotation.z = vehicle->rotation.z;
    tank->left_tracks = left_tracks;
    tank->right_tracks = right_tracks;
    tank->left_turn = tank->right_turn = 0;
    tank->speed = tank->track_speed = 0.0f;
    tank->spare_state = 0;
    tank->state = TANK_DRIVING;
    tank->count = (s32)(vehicle->position.x * vehicle->position.z / 100.0f) & 63;
    tank->speed = 0.35f;
    tank->sound = 0;
    tank->motion = motion;
    tank->time = 0.0f;
    tank->rate = rate;
    tank->map = map;
    tank->mesh = mesh;
    tank->end = end;
    tank->end_time = 999999.0f;
    return vehicle;
}

void tank_set_end_time(Vehicle *vehicle, f32 time)
{
    Tank *tank = vehicle->task.memory;

    tank->end_time = time;
}

void street_car_update(Vehicle *vehicle)
{
    static const Vec smoke_points[8] = {
        { 0.0f, 0.0f, 0.0f },
        { 10.0f, 10.0f, 10.0f },
        { -10.0f, -10.0f, -10.0f },
        { 10.0f, -10.0f, 10.0f },
        { -10.0f, -10.0f, 10.0f },
        { 10.0f, -10.0f, -10.0f },
        { -10.0f, -10.0f, 10.0f },
        { 10.0f, -10.0f, -10.0f }
    };
    static const f32 power[2] = { 3.5f, 3.0f };
    static const Angles spin[2] = { { 364, 218, 182 }, { 364, 218, 182 } };
    static const f32 street_car_unused_rates[12] = {
        0.95f, 0.99f, 0.93f, 0.97f, 0.93f, 0.96f, 0.97f, 0.94f, 0.97f, 0.99f, 0.95f, 0.95f
    };
    Vec way;
    Vec unused[2];
    Car *car;
    f32 dx, dy, dz;
    f32 ahead;
    f32 distance;

    car = vehicle->task.memory;
    switch (car->state) {
    case CAR_ON_ROAD:
        dx = player_position.x - vehicle->position.x;
        dy = player_position.y - vehicle->position.y;
        dz = player_position.z - vehicle->position.z;
        distance = dx * dx + dy * dy + dz * dz;
        if (distance < SQUARE(500.0f)) {
            dx *= player_direction.x;
            dy *= player_direction.y;
            dz *= player_direction.z;
            ahead = dx + dy + dz;
            if (ahead < 0.0f) {
                distance = dx * dx + dy * dy + dz * dz;
                if (ahead * ahead > distance * (0.9f * 0.9)) {
                    vehicle->map = car->map;
                    vehicle->mesh = car->mesh;
                    if (vehicle->health <= 0) {
                        VEC_SUB(way, vehicle->position, player_position);
                        if (way.y > -50.0)
                            way.y = -50.0f;
                        distance = vec_distance(&vehicle->position, &player_position);
                        if (distance < 1e-5f)
                            distance = 0.1f;
                        VEC_DIVIDE(way, distance);
                        way.y += way.y * -1.6f;

                        car->velocity.x = way.x * power[car->kind] * BLAST_POWER(distance);
                        car->velocity.y = way.y * power[car->kind] * BLAST_POWER(distance);
                        car->velocity.z = way.z * power[car->kind] * BLAST_POWER(distance);
                        car->timer = 0;
                        CAR_SET_SPIN(car, vehicle, way, spin[car->kind]);
                        car->state++;

                        fragment_burst_create_up(&vehicle->position, 30.0f);
                        sound_play(SE_TRUCK_EXPLOSION);
                        blast_create(&vehicle->position, 8, 35.0f, 50.0f, vehicle->player);
                        smoke_column_create(&vehicle->position, &tank_up_vector,
                            (f32)random_range(0, 100) / 300.0 + 0.8, 1800);
                        score_add(vehicle->player, 50, &vehicle->position);
                    }
                }
            }
        } else {
            vehicle->map = 0;
            vehicle->mesh = 0;
        }
        break;

    case CAR_FLYING: {
        Vec ray;
        Vec unused2[3];

        distance = SQUARE(car->velocity.x) + SQUARE(car->velocity.y) + SQUARE(car->velocity.z);
        if (distance < SQUARE(50.0f)) {
            distance = square_root(distance);
            if (distance < 1e-6f) {
                ray.x = ray.y = ray.z = 0.0f;
            } else {
                ray.x = car->velocity.x / distance * 50.0f;
                ray.y = car->velocity.y / distance * 50.0f;
                ray.z = car->velocity.z / distance * 50.0f;
            }
        } else {
            ray.x = car->velocity.x;
            ray.y = car->velocity.y;
            ray.z = car->velocity.z;
        }

        VEC_INC(vehicle->position, car->velocity);
        VEC_INC(vehicle->rotation, car->spin);
        car->velocity.y += VEHICLE_GRAVITY * FRAME_SECONDS * FRAME_SECONDS;
        car->velocity.x *= 0.95f;
        car->velocity.z *= 0.95f;
        car->timer++;
        if (vehicle->position.y < 0.0f || car->timer > 60)
            vehicle_mark_removed(vehicle);
        break;
    }
    }
}

void street_car_draw(Vehicle *vehicle)
{
    f32 x = camera.position.x - vehicle->position.x;
    f32 y = camera.position.y - vehicle->position.y;
    f32 z = camera.position.z - vehicle->position.z;
    f32 distance = x * x + y * y + z * z;
    Car *car;

    if (distance < SQUARE(2000.0f)) {
        if (view_has_point_or_near(&vehicle->position, -0.5, 200)) {
            car = vehicle->task.memory;
            switch (car->state) {
            case CAR_ON_ROAD:
                if (distance < SQUARE(700.0f)) {
                    VEHICLE_ENTER(vehicle);
                    if (distance > SQUARE(250.0f)) {
                        model_draw(car->middle);
                    } else {
                        model_draw(car->body);
                        model_draw(car->glass);
                        CAR_DRAW_WHEELS(car);
                    }
                    mat_pop();
                }
                break;

            case CAR_FLYING:
                VEHICLE_ENTER(vehicle);
                model_draw(car->body);
                CAR_DRAW_WHEELS(car);
                mat_pop();
                break;
            }
        }
    }
}

Vehicle *street_car_setup(Vehicle *vehicle, const s32 *models, const Vec *front_place, const Vec *rear_place,
    const ShapeMap *map, const MeshFace *mesh)
{
    Car *car;
    s32 unused[4];
    u32 kind;

    car = heap_alloc(sizeof(Car));
    car->next = 0;
    vehicle->task.memory = car;
    car->body = *models++;
    car->middle = *models++;
    car->far = *models++;
    car->front_wheel = *models++;
    car->rear_wheel = *models++;
    car->glass = *models++;
    kind = *models;
    if (kind > 2)
        kind = 2;
    car->kind = kind;
    car->front_place = *front_place;
    car->rear_place = *rear_place;
    car->map = map;
    car->mesh = mesh;
    car->state = CAR_ON_ROAD;
    return vehicle;
}
