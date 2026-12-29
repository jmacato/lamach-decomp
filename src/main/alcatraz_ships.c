#include "translate.h"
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
#include "sound.h"
#include "vector.h"
#include "matrix.h"

enum { BODIES = 2 };

typedef struct {
    struct Memory *next;
    s32 hull;
    s32 number;
    s32 far_hull;
    s32 bodies[BODIES];
    Vec body_positions[BODIES];
    Angles16 body_rotations[BODIES];
    f32 frame;
    s32 wave_angle;
    s32 wave_speed;
    const MotionData *motion;
    const ShapeMap *map;
    const MeshFace *mesh;
    s32 (*can_move)(void);
} Warship;

typedef struct {
    struct Memory *next;
    s32 body;
    s32 barrels;
    s32 base;
    s32 wreck;
    s32 base_wreck;
    u32 time;
    u32 state;
    u32 period;
    s32 pitch;
    s32 goal_pitch;
    s32 goal_yaw;
    const ShapeMap *map;
    const MeshFace *mesh;
} TowerGun;

typedef struct {
    struct Memory *next;
    s32 body;
    s32 fan;
    s32 container;
    s32 state;
    s32 sounds;
    s32 wait;
    f32 frame;
    s32 fan_angle;
    s32 container_angle;
    const MotionData *motion;
    s32 (*can_leave)(void);
    Vec velocity;
    Vec offset;
} Hovercraft;

enum {
    GUN_AIM,
    GUN_LIFT,
    GUN_FIRE
};

enum {
    CONTAINER_TIED,
    CONTAINER_FALLS
};

#define WAIT_FRAME 340.0f

#define TURN(now, goal, step) \
    if (goal < now) { \
        now -= step; \
        if (now < goal) \
            now = goal; \
    } else if (goal > now) { \
        now += step; \
        if (now > goal) \
            now = goal; \
    }

#define TURN_VECTOR(rotation, from, to) \
    mat_push_unit(); \
    MAT_TURN(rotation); \
    mat_apply(from, to); \
    mat_pop()

extern s32 view_has_point_or_near();
extern void carrier_show_spray();

static const Vec zero = { 0.0f, 0.0f, 0.0f };

Angles tower_base_rotation = { 0, 0, 0 };
Vec tower_up_vector = { 0.0f, 1.0f, 0.0f };

void warship_update(Vehicle *vehicle)
{
    Warship *ship = vehicle->task.memory;
    Vec scale;
    Angles16 rotation;
    f32 frame = motion_read_object_smooth(ship->motion, ship->frame, 1.0f, &vehicle->position, &rotation,
        &scale);

    vehicle->position.y += sin_angle(ship->wave_angle) * 10.0f - 40.0f;
    vehicle->rotation.x = rotation.x + sin_angle(ship->wave_angle * 2) * 291.0f;
    vehicle->rotation.y = rotation.y;
    vehicle->rotation.z = rotation.z + sin_angle(ship->wave_angle * 3) * 400.0f;
    if (ship->can_move && ship->can_move())
        ship->frame = frame;
    ship->wave_angle += ship->wave_speed;
}

void warship_draw(Vehicle *vehicle)
{
    Warship *ship = vehicle->task.memory;
    f32 distance;

    view_has_point_or_near(&vehicle->position, -0.3f);
    distance = vec_distance_squared(&camera.position, &vehicle->position);

    mat_push();
    TRANSLATE(vehicle->position);
    MAT_TURN(vehicle->rotation);
    if (distance < SQUARE(1500.0f)) {
        model_draw(ship->hull);
        model_draw(ship->number);
        if (ship->bodies[0]) {
            mat_push();
            TRANSLATE(ship->body_positions[0]);
            MAT_TURN(ship->body_rotations[0]);
            model_draw(ship->bodies[0]);
            mat_pop();
        }
        if (ship->bodies[1]) {
            TRANSLATE(ship->body_positions[1]);
            MAT_TURN(ship->body_rotations[1]);
            model_draw(ship->bodies[1]);
        }
    } else {
        model_draw(ship->far_hull);
    }
    mat_pop();
}

Vehicle *warship_setup(Vehicle *vehicle, s32 hull, s32 number, s32 far_hull,
    s32 first_body, Vec *first_position, Angles16 *first_rotation,
    s32 second_body, Vec *second_position, Angles16 *second_rotation,
    const MotionData *motion, const ShapeMap *map, const MeshFace *mesh, f32 frame, s32 (*can_move)(void))
{
    Warship *ship = heap_alloc(sizeof(Warship));
    Vec scale;
    Angles16 rotation;

    ship->next = 0;
    vehicle->task.memory = ship;
    ship->motion = motion;
    motion_read_object_smooth(motion, 0.0f, 1.0f, &vehicle->position, &rotation, &scale);
    vehicle->position.y -= 50.0f;
    vehicle->rotation.x = rotation.x;
    vehicle->rotation.y = rotation.y;
    vehicle->rotation.z = rotation.z;

    ship->hull = hull;
    ship->number = number;
    ship->far_hull = far_hull;
    ship->frame = frame;
    ship->wave_angle = (number & 7) * 32768;
    ship->wave_speed = (number & 3) * 36 + 72;

    ship->bodies[0] = first_body;
    if (first_position) {
        ship->body_positions[0] = *first_position;
        ship->body_rotations[0] = *first_rotation;
    }
    ship->bodies[1] = second_body;
    if (second_position) {
        ship->body_positions[1] = *second_position;
        ship->body_rotations[1] = *second_rotation;
    }
    ship->can_move = can_move;
    return vehicle;
}

void tower_gun_update(Vehicle *vehicle)
{
    TowerGun *gun = vehicle->task.memory;
    Vec muzzles[2];
    Vec direction;

    if (vehicle->health <= 0) {
        vehicle->map = 0;
        vehicle->mesh = 0;
        scenery_set_near(scenery_create(gun->wreck, &vehicle->position, &vehicle->rotation, -0.4f, 0),
            150.0f);
        scenery_set_near(scenery_create(gun->base_wreck, &vehicle->position, &tower_base_rotation, -0.4f, 0),
            150.0f);

        mat_push();
        TRANSLATE(vehicle->position);
        model_draw(gun->base_wreck);
        mat_pop();

        fragment_burst_create_up(&vehicle->position, 30.0f);
        sound_play(SE_TRUCK_EXPLOSION);
        vehicle_mark_removed(vehicle);
        smoke_column_create(&vehicle->position, &tower_up_vector, 1.5f, 1800);
        score_add(vehicle->player, 200, &vehicle->position);
        return;
    }

    if (vec_distance_squared(&vehicle->position, &camera.position) < SQUARE(800.0)) {
        vehicle->map = gun->map;
        vehicle->mesh = gun->mesh;
    } else {
        vehicle->map = 0;
        vehicle->mesh = 0;
    }

    switch (gun->state) {
    case GUN_AIM:
        TURN(gun->pitch, gun->goal_pitch, 36);
        TURN(vehicle->rotation.y, gun->goal_yaw, 109);
        if (gun->goal_pitch == gun->pitch && gun->goal_yaw == vehicle->rotation.y)
            gun->state = GUN_FIRE;
        break;

    case GUN_LIFT:
        TURN(gun->pitch, gun->goal_pitch, 27);
        if (gun->goal_pitch == gun->pitch)
            gun->state = GUN_FIRE;
        break;

    case GUN_FIRE:
        gun->time++;
        if ((gun->time & 7) == 0) {
            if (random_range(0, 10) < 4) {
                mat_push_unit();
                TRANSLATE(vehicle->position);
                mat_turn_y(vehicle->rotation.y);
                mat_translate(0.0f, 43.0f, -11.0f);
                mat_turn_x(gun->pitch);
                mat_apply_xyz(-5.5f, 0.0f, -94.0f, &muzzles[0].x, &muzzles[0].y, &muzzles[0].z);
                mat_apply_xyz(5.5f, 0.0f, -94.0f, &muzzles[1].x, &muzzles[1].y, &muzzles[1].z);
                mat_pop();

                mat_push_unit();
                mat_turn_y(vehicle->rotation.y);
                mat_turn_x(gun->pitch);
                mat_apply_xyz(0.0f, 0.0f, -1.0f, &direction.x, &direction.y, &direction.z);
                mat_pop();

                tracer_create(&muzzles[0], &direction);
                tracer_create(&muzzles[1], &direction);
            }
        }
        if (gun->time % gun->period == gun->period - 1) {
            gun->time = 0;
            gun->state = random_range(GUN_AIM, GUN_LIFT);
            gun->goal_pitch = random_range(-7281, 0);
            gun->goal_yaw = random_range(-32768, 32768);
            gun->period = random_range(60, 160);
        }
        break;
    }
}

void tower_gun_draw(Vehicle *vehicle)
{
    TowerGun *gun = vehicle->task.memory;

    mat_push();
    TRANSLATE(vehicle->position);
    model_draw(gun->base);
    if (view_has_point_or_near(&vehicle->position, -0.5, 500)) {
        mat_turn_y(vehicle->rotation.y);
        model_draw(gun->body);
        mat_translate(0.0f, 43.0f, -11.0f);
        mat_turn_x(gun->pitch);
        model_draw(gun->barrels);
    }
    mat_pop();
}

Vehicle *tower_gun_setup(Vehicle *vehicle, s32 body, s32 barrels, s32 base, s32 wreck, s32 base_wreck,
    const ShapeMap *map, const MeshFace *mesh)
{
    TowerGun *gun = heap_alloc(sizeof(TowerGun));

    gun->next = 0;
    vehicle->task.memory = gun;
    gun->body = body;
    gun->barrels = barrels;
    gun->base = base;
    gun->wreck = wreck;
    gun->base_wreck = base_wreck;
    gun->map = map;
    gun->mesh = mesh;
    gun->time = 0;
    gun->state = GUN_FIRE;
    gun->pitch = 0;
    gun->period = random_range(60, 160);
    return vehicle;
}

void hovercraft_update(Vehicle *vehicle)
{
    Hovercraft *craft = vehicle->task.memory;
    Vec scale;
    Angles16 rotation;
    f32 frame;
    f32 distance;

    frame = motion_read_object_smooth(craft->motion, craft->frame, 1.0f, &vehicle->position, &rotation,
        &scale);
    vehicle->rotation.x = rotation.x;
    vehicle->rotation.y = rotation.y;
    vehicle->rotation.z = rotation.z;
    craft->fan_angle += 7281;

    switch (craft->state) {
    case CONTAINER_TIED:
        if (craft->frame >= frame) {
            craft->velocity.x = 0.0f;
            craft->velocity.y = 2.0f;
            craft->velocity.z = 5.0f;
            TURN_VECTOR(vehicle->rotation, craft->velocity, &craft->velocity);
            craft->velocity.x = -craft->velocity.x;
            craft->velocity.z = -craft->velocity.z;
            craft->offset.x = craft->offset.y = craft->offset.z = 0.0f;
            craft->wait = 10;
            craft->container_angle = 1;
            craft->state++;
        }
        carrier_show_spray(craft->frame, &vehicle->position, &vehicle->rotation);
        if (craft->can_leave && !craft->can_leave()) {
            if (frame <= WAIT_FRAME)
                craft->frame = frame;
        } else if (craft->frame < frame) {
            craft->frame = frame;
        }
        break;

    case CONTAINER_FALLS:
        if (craft->wait) {
            craft->wait--;
        } else {
            Vec position;
            Vec offset;
            f32 last_height = vehicle->position.y + craft->offset.y;

            VEC_INC(craft->offset, craft->velocity);
            craft->velocity.x *= 0.98f;
            craft->velocity.y += VEHICLE_GRAVITY * FRAME_SECONDS * FRAME_SECONDS * 2.0;
            craft->velocity.z *= 0.98f;
            craft->container_angle -= 91;

            TURN_VECTOR(vehicle->rotation, craft->offset, &offset);
            VEC_ADD(position, vehicle->position, offset);
            if (position.y < (f32)SEA_HEIGHT && last_height >= (f32)SEA_HEIGHT)
                flipbook_create(&position, &vec_zero, &vec_zero, FLIPBOOK_WATER_ENTER_SPLASH, 1.5f);
        }
        break;
    }

    distance = vec_distance_squared(&player_position, &vehicle->position);
    if (!(craft->sounds & ENGINE_ON)) {
        if (distance < SQUARE(500.0f)) {
            sound_play(SE_HOVERCRAFT_NEAR);
            craft->sounds = ENGINE_ON;
        }
    } else if (!(craft->sounds & ENGINE_OFF)) {
        if (distance > SQUARE(600.0f)) {
            sound_play(SE_HOVERCRAFT_STOP);
            craft->sounds |= ENGINE_OFF;
        }
    }
}

void hovercraft_draw(Vehicle *vehicle)
{
    Hovercraft *craft = vehicle->task.memory;

    if (view_has_point_or_near(&vehicle->position, -0.6f, 400.0)) {
        if (!(game_flags & GAME_HIDE_ENEMIES)) {
            mat_push();
            TRANSLATE(vehicle->position);
            MAT_TURN(vehicle->rotation);
            model_draw(craft->body);

            if (craft->state == CONTAINER_TIED) {
                model_draw(craft->container);
            } else {
                mat_push();
                TRANSLATE(craft->offset);
                mat_turn_z(craft->container_angle);
                model_draw(craft->container);
                mat_pop();
            }

            mat_push();
            mat_translate(0.0f, 39.5f, -47.0f);
            mat_turn_x(craft->fan_angle);
            model_draw(craft->fan);
            mat_pop();

            mat_translate(0.0f, 39.5f, 47.0f);
            mat_turn_x(craft->fan_angle);
            model_draw(craft->fan);
            mat_pop();
        }
    }
}

Vehicle *hovercraft_setup(Vehicle *vehicle, s32 body, s32 fan, s32 container, const MotionData *motion,
    s32 (*can_leave)(void))
{
    Hovercraft *craft = heap_alloc(sizeof(Hovercraft));

    craft->next = 0;
    vehicle->task.memory = craft;
    craft->body = body;
    craft->fan = fan;
    craft->container = container;
    craft->motion = motion;
    craft->fan_angle = 0;
    craft->frame = 0.0f;
    craft->can_leave = can_leave;
    craft->state = CONTAINER_TIED;
    craft->sounds = 0;
    return vehicle;
}
