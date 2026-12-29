#include "translate.h"
#include "vehicle.h"
#include "heap.h"
#include "task.h"
#include "path.h"
#include "ai.h"
#include "effect.h"
#include "player.h"
#include "shot.h"
#include "sound.h"
#include "view.h"
#include "vector.h"

typedef struct {
    struct Memory *next;
    Vehicle *base;
    Vec position;
    Vec left;
    Vec right;
    s32 angle;
    s32 target;
    s32 model;
    u32 time;
    u32 dead_time;
    s32 (*hidden)(void);
} TrainTurret;

typedef struct {
    struct Memory *next;
    Vehicle *base;
    Vec position;
    Vec muzzle;
    Angles rotation;
    s32 pitch;
    s32 yaw;
    u32 count;
    s32 model;
    s32 barrel;
    u32 time;
    u32 dead_time;
    s32 (*hidden)(void);
} TrainGun;

typedef struct {
    struct Memory *next;
    s32 opens;
    Vehicle *base;
    s32 pad;
    s32 model;
    f32 time;
    const MotionData *motion;
    s32 (*start)(void);
} Hatch;

/* Each step lasts 16 frames, and a pattern has 16 steps. */
#define STEP_TIME 16
#define PATTERN_SIZE 16
#define STEP(time) ((time) / STEP_TIME % PATTERN_SIZE)

enum { TURRET_AIMS, TURRET_FIRES_LEFT, TURRET_TURNS, TURRET_FIRES_RIGHT };
enum { GUN_WAITS, GUN_FIRES, GUN_AIMS };

#define AIM_TIME (STEP_TIME - 1)
#define TURN_SPEED 91
#define GUN_MAX_PITCH 5461
#define BLAST_TIME 25

extern void model_draw();
extern void shot_create(Vec *, Vec *, Vec *, u32, s32);
extern void mat_to_zyx_radians(Matrix *, Vec *);

static const Vec zero = { 0.0f, 0.0f, 0.0f };

void train_turret_update(Vehicle *vehicle)
{
    static const u16 pattern[PATTERN_SIZE] = {
        TURRET_AIMS, TURRET_TURNS, TURRET_TURNS, TURRET_TURNS,
        TURRET_AIMS, TURRET_FIRES_LEFT, TURRET_FIRES_RIGHT, TURRET_FIRES_LEFT,
        TURRET_AIMS, TURRET_TURNS, TURRET_TURNS, TURRET_TURNS,
        TURRET_AIMS, TURRET_FIRES_RIGHT, TURRET_FIRES_LEFT, TURRET_FIRES_RIGHT,
    };
    static const Vec blast_places[8] = {
        { 0.0f, 0.0f, 0.0f },
        { 10.0f, 10.0f, 5.0f },
        { -5.0f, -10.0f, -5.0f },
        { 10.0f, -5.0f, 10.0f },
        { -10.0f, -10.0f, 5.0f },
        { 5.0f, -10.0f, -10.0f },
        { -10.0f, -10.0f, -5.0f },
        { 5.0f, -10.0f, -10.0f },
    };
    TrainTurret *turret = vehicle->task.memory;
    Vehicle *base;
    s32 i;
    Vec work, left, right, place;

    if (turret == 0)
        return;
    if (turret->hidden && turret->hidden()) {
        vehicle->map = 0;
        vehicle->mesh = 0;
        return;
    }
    base = turret->base;
    left = turret->left;
    right = turret->right;
    mat_push();
    TRANSLATE(base->position);
    MAT_TURN(base->rotation);
    TRANSLATE(turret->position);
    mat_apply_xyz(0.0f, 0.0f, 0.0f, &vehicle->position.x, &vehicle->position.y, &vehicle->position.z);
    mat_turn_y(turret->angle);
    mat_apply_xyz(-4.0f, -7.0f, 41.5f, &turret->left.x, &turret->left.y, &turret->left.z);
    mat_apply_xyz(4.0f, -7.0f, 41.5f, &turret->right.x, &turret->right.y, &turret->right.z);
    if (vehicle->health <= 0) {
        if (turret->dead_time == 0)
            sound_play(SE_TRUCK_EXPLOSION);
        if (turret->dead_time < BLAST_TIME) {
            for (i = 0; i < 6; i++) {
                VEC_ADD(place, vehicle->position, blast_places[turret->dead_time & 7]);
                flipbook_create(&place, &vec_zero, &vec_zero, FLIPBOOK_EXPLOSION, random_range(2, 4));
            }
            turret->dead_time++;
        } else {
            vehicle->flags = VEHICLE_DELETE;
            score_add(vehicle->player, 500, &vehicle->position);
            player_hits_add(vehicle->player);
        }
        mat_pop();
        return;
    }
    work.x = player_position.x - vehicle->position.x;
    work.z = player_position.z - vehicle->position.z;
    turret->target = -atan2_angle(work.x, work.z) - base->rotation.y;
    if (pattern[STEP(turret->time)] == TURRET_TURNS) {
        if (turret->angle < turret->target) {
            turret->angle += TURN_SPEED;
            if (turret->angle > turret->target)
                turret->angle = turret->target;
        } else if (turret->angle > turret->target) {
            turret->angle -= TURN_SPEED;
            if (turret->angle < turret->target)
                turret->angle = turret->target;
        }
    }
    mat_unit();
    MAT_TURN(base->rotation);
    mat_turn_y(turret->angle);
    mat_to_zyx_radians(0, &work);
    vehicle->rotation.x = TO_ANGLE(work.x);
    vehicle->rotation.y = TO_ANGLE(work.y);
    vehicle->rotation.z = TO_ANGLE(work.z);
    mat_pop();
    switch (pattern[STEP(turret->time)]) {
    case TURRET_AIMS:
        target_mark_time_draw(&vehicle->position, AIM_TIME - turret->time % STEP_TIME, AIM_TIME);
        break;
    case TURRET_FIRES_LEFT:
    case TURRET_FIRES_RIGHT:
        target_mark_time_draw(&vehicle->position, 0, AIM_TIME);
        break;
    }
    if (turret->time % STEP_TIME == 0 && player_safe_time == 0) {
        Vec speed;

        if (pattern[STEP(turret->time)] == TURRET_FIRES_LEFT) {
            VEC_SUB(speed, turret->left, left);
            shot_create(&player_position, &turret->left, &speed, SHOT_SHELL, 0);
            light_flash_start(450.0f, 0.3f, 6);
            sound_play(SE_TURRET_SHOT);
        }
        if (pattern[STEP(turret->time)] == TURRET_FIRES_RIGHT) {
            VEC_SUB(speed, turret->right, right);
            shot_create(&player_position, &turret->right, &speed, SHOT_SHELL, 0);
            light_flash_start(450.0f, 0.3f, 6);
            sound_play(SE_TURRET_SHOT);
        }
    }
    turret->time++;
}

void train_turret_draw(Vehicle *vehicle)
{
    TrainTurret *turret = vehicle->task.memory;

    if (turret && view_has_point(&vehicle->position, -0.8f)) {
        mat_push();
        TRANSLATE(vehicle->position);
        MAT_TURN(vehicle->rotation);
        model_draw(turret->model);
        mat_pop();
    }
}

Vehicle *train_turret_start(Vehicle *vehicle)
{
    TrainTurret *turret = heap_alloc(sizeof(TrainTurret));

    turret->next = 0;
    vehicle->task.memory = turret;
    turret->base = 0;
    turret->model = -1;
    turret->position = turret->left = turret->right = zero;
    turret->angle = turret->target = 0;
    turret->time = turret->dead_time = 0;
    return vehicle;
}

void train_turret_stop(Vehicle *vehicle)
{
}

void train_turret_init(Vehicle *vehicle, Vehicle *base, s32 model, const ShapeMap *map, const MeshFace *mesh,
    s32 (*hidden)(void))
{
    TrainTurret *turret = vehicle->task.memory;

    if (turret) {
        turret->base = base;
        turret->model = model;
        turret->position.x = vehicle->position.x;
        turret->position.y = vehicle->position.y;
        turret->position.z = vehicle->position.z;
        turret->hidden = hidden;
    }
    vehicle->map = map;
    vehicle->mesh = mesh;
}

void train_gun_update(Vehicle *vehicle)
{
    static const u16 pattern[PATTERN_SIZE] = {
        GUN_WAITS, GUN_WAITS, GUN_AIMS, GUN_FIRES, GUN_WAITS, GUN_WAITS, GUN_AIMS, GUN_FIRES,
        GUN_WAITS, GUN_WAITS, GUN_AIMS, GUN_FIRES, GUN_WAITS, GUN_WAITS, GUN_AIMS, GUN_FIRES,
    };
    static const Vec blast_places[8] = {
        { 0.0f, 0.0f, 0.0f },
        { 10.0f, 10.0f, 5.0f },
        { -5.0f, -10.0f, -5.0f },
        { 10.0f, -5.0f, 10.0f },
        { -10.0f, -10.0f, 5.0f },
        { 5.0f, -10.0f, -10.0f },
        { -10.0f, -10.0f, -5.0f },
        { 5.0f, -10.0f, -10.0f },
    };
    TrainGun *gun = vehicle->task.memory;
    Vehicle *base;
    s32 i, angle;
    Vec work, muzzle, place;

    if (gun == 0)
        return;
    if (gun->hidden && gun->hidden()) {
        vehicle->map = 0;
        vehicle->mesh = 0;
        return;
    }
    base = gun->base;
    muzzle = gun->muzzle;
    mat_push();
    TRANSLATE(base->position);
    MAT_TURN(base->rotation);
    TRANSLATE(gun->position);
    mat_apply_xyz(0.0f, 0.0f, 0.0f, &vehicle->position.x, &vehicle->position.y, &vehicle->position.z);
    MAT_TURN(gun->rotation);
    mat_apply_xyz(0.0f, 3.0f, 23.5f, &gun->muzzle.x, &gun->muzzle.y, &gun->muzzle.z);
    if (vehicle->health <= 0) {
        if (gun->dead_time == 0)
            sound_play(SE_TRUCK_EXPLOSION);
        if (gun->dead_time < BLAST_TIME) {
            for (i = 0; i < 6; i++) {
                VEC_ADD(place, vehicle->position, blast_places[gun->dead_time & 7]);
                flipbook_create(&place, &vec_zero, &vec_zero, FLIPBOOK_EXPLOSION, random_range(2, 3));
            }
            gun->dead_time++;
        } else {
            vehicle->flags = VEHICLE_DELETE;
            score_add(vehicle->player, 300, &vehicle->position);
            player_hits_add(vehicle->player);
        }
        mat_pop();
        return;
    }
    mat_unit();
    MAT_TURN_BACK(base->rotation);
    mat_apply_xyz(player_position.x - vehicle->position.x, player_position.y - vehicle->position.y,
        player_position.z - vehicle->position.z, &work.x, &work.y, &work.z);
    angle = atan2_angle(work.x, work.z);
    if (gun->rotation.z < 0)
        angle = -angle;
    gun->pitch = angle;
    if (gun->pitch < 0)
        gun->pitch = 0;
    else if (gun->pitch > GUN_MAX_PITCH)
        gun->pitch = GUN_MAX_PITCH;
    if (gun->count % 32 == 0) {
        angle = atan2_angle(work.y, work.z);
        if (gun->rotation.z < 0)
            angle = -angle;
        gun->yaw = angle;
    }
    gun->rotation.x = gun->pitch;
    if (gun->rotation.y < gun->yaw) {
        gun->rotation.y += TURN_SPEED;
        if (gun->rotation.y > gun->yaw)
            gun->rotation.y = gun->yaw;
    } else if (gun->rotation.y > gun->yaw) {
        gun->rotation.y -= TURN_SPEED;
        if (gun->rotation.y < gun->yaw)
            gun->rotation.y = gun->yaw;
    }
    gun->count++;
    mat_unit();
    MAT_TURN(base->rotation);
    mat_turn_z(gun->rotation.z);
    mat_turn_y(gun->rotation.y);
    mat_to_zyx_radians(0, &work);
    vehicle->rotation.x = TO_ANGLE(work.x);
    vehicle->rotation.y = TO_ANGLE(work.y);
    vehicle->rotation.z = TO_ANGLE(work.z);
    mat_pop();
    switch (pattern[STEP(gun->time)]) {
    case GUN_AIMS:
        target_mark_time_draw(&vehicle->position, AIM_TIME - gun->time % STEP_TIME, AIM_TIME);
        break;
    case GUN_FIRES:
        target_mark_time_draw(&vehicle->position, 0, AIM_TIME);
        break;
    }
    if (gun->time % STEP_TIME == 0 && pattern[STEP(gun->time)] == GUN_FIRES && player_safe_time == 0) {
        Vec speed;

        VEC_SUB(speed, gun->muzzle, muzzle);
        shot_create(&player_position, &gun->muzzle, &speed, SHOT_SHELL, 0);
        light_flash_start(450.0f, 0.3f, 6);
        sound_play(SE_TRAIN_GUN_SHOT);
    }
    gun->time++;
}

void train_gun_draw(Vehicle *vehicle)
{
    TrainGun *gun = vehicle->task.memory;

    if (gun && view_has_point(&vehicle->position, -0.8f)) {
        mat_push();
        TRANSLATE(vehicle->position);
        MAT_TURN(vehicle->rotation);
        model_draw(gun->model);
        mat_turn_x(gun->rotation.x);
        model_draw(gun->barrel);
        mat_pop();
    }
}

Vehicle *train_gun_start(Vehicle *vehicle)
{
    TrainGun *gun = heap_alloc(sizeof(TrainGun));

    gun->next = 0;
    vehicle->task.memory = gun;
    gun->base = 0;
    gun->model = gun->barrel = -1;
    gun->pitch = gun->yaw = gun->count = 0;
    gun->position = gun->muzzle = zero;
    gun->time = gun->dead_time = 0;
    return vehicle;
}

void train_gun_stop(Vehicle *vehicle)
{
}

void train_gun_init(Vehicle *vehicle, Vehicle *base, s32 model, s32 barrel, const ShapeMap *map, const MeshFace *mesh,
    s32 (*hidden)(void))
{
    TrainGun *gun = vehicle->task.memory;

    if (gun) {
        gun->base = base;
        gun->model = model;
        gun->barrel = barrel;
        gun->position.x = vehicle->position.x;
        gun->position.y = vehicle->position.y;
        gun->position.z = vehicle->position.z;
        gun->rotation.x = vehicle->rotation.x;
        gun->rotation.y = vehicle->rotation.y;
        gun->rotation.z = vehicle->rotation.z;
        gun->hidden = hidden;
    }
    vehicle->map = map;
    vehicle->mesh = mesh;
}

void hatch_update(Vehicle *vehicle)
{
    Hatch *hatch = vehicle->task.memory;
    Vehicle *base;
    f32 time;
    Vec position, scale, work;
    Angles16 angles;

    if (hatch) {
        base = hatch->base;
        time = motion_read_object(hatch->motion, hatch->time, 1.0f, &position, &angles, &scale);
        switch (hatch->opens) {
        case 1:
            if (hatch->time < time)
                hatch->time = time;
            break;
        default:
            if (hatch->start())
                hatch->opens = 1;
            break;
        }
        mat_push();
        TRANSLATE(base->position);
        MAT_TURN(base->rotation);
        mat_apply_xyz(position.x, position.y, position.z, &vehicle->position.x, &vehicle->position.y,
            &vehicle->position.z);
        mat_unit();
        MAT_TURN(base->rotation);
        MAT_TURN(angles);
        mat_to_zyx_radians(0, &work);
        vehicle->rotation.x = TO_ANGLE(work.x);
        vehicle->rotation.y = TO_ANGLE(work.y);
        vehicle->rotation.z = TO_ANGLE(work.z);
        mat_pop();
    }
}

void hatch_draw(Vehicle *vehicle)
{
    Hatch *hatch = vehicle->task.memory;

    if (hatch && view_has_point(&vehicle->position, 0.0f)) {
        mat_push();
        TRANSLATE(vehicle->position);
        MAT_TURN(vehicle->rotation);
        model_draw(hatch->model);
        mat_pop();
    }
}

Vehicle *hatch_start(Vehicle *vehicle)
{
    Hatch *hatch = heap_alloc(sizeof(Hatch));

    hatch->next = 0;
    vehicle->task.memory = hatch;
    hatch->base = 0;
    return vehicle;
}

void hatch_stop(Vehicle *vehicle)
{
}

void hatch_init(Vehicle *vehicle, Vehicle *base, s32 (*start)(void), s32 model, const MotionData *motion,
    const ShapeMap *map, const MeshFace *mesh)
{
    Hatch *hatch = vehicle->task.memory;

    if (hatch) {
        hatch->base = base;
        hatch->opens = 0;
        hatch->start = start;
        hatch->time = 0.0f;
        hatch->model = model;
        hatch->motion = motion;
    }
    vehicle->map = map;
    vehicle->mesh = mesh;
    vehicle->parent = (Actor *)base;
}
