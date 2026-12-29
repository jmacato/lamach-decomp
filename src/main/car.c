#include "translate.h"
#include "vehicle.h"
#include "camera.h"
#include "heap.h"
#include "task.h"
#include "path.h"
#include "ai.h"
#include "draw.h"
#include "effect.h"
#include "ground.h"
#include "player.h"
#include "shot.h"
#include "sound.h"
#include "vector.h"

enum { PARKED_START, PARKED_STANDING, PARKED_FLYING, PARKED_GONE };

typedef struct {
    struct Memory *next;
    s32 body;
    s32 middle;
    s32 far;
    s32 glass;
    s32 front_wheel;
    s32 rear_wheel;
    s32 unbreakable;
    Vec front_place;
    Vec rear_place;
    Vec velocity;
    f32 time;
    u8 pad[6];
    Angles16 spin;
    s32 turn;
    u16 state;
    u16 timer;
    u16 kind;
    const MotionData *motion;
    const ShapeMap *map;
    const MeshFace *mesh;
} Car;

typedef struct {
    Car car;
    s32 whole;
} ParkedCar;

typedef struct {
    struct Memory *next;
    u16 sound;
    f32 time;
    f32 speed;
    s32 body;
    s32 wreck;
    s32 rotor;
    s32 tail;
    f32 rotor_turn;
    f32 tail_turn;
    Vec velocity;
    const MotionData *motion;
    const ShapeMap *second_map;
    const ShapeMap *third_map;
    const ShapeMap *wreck_map;
    const MeshFace *second_mesh;
    const MeshFace *third_mesh;
    const MeshFace *wreck_mesh;
    s32 (*can_leave)(void);
    s32 broken;
    s32 arrived;
} Helicopter;

typedef struct {
    struct Memory *next;
    s32 model;
    s32 (*can_leave)(void);
} StillModel;

typedef struct {
    struct Memory *next;
    s32 broken;
    s32 body;
    s32 wreck;
    s32 wheels;
} Truck;

extern Matrix car_last_matrix;

extern s32 view_has_point();
extern s32 view_has_point_or_near();
extern void shard_create();
extern void explosion_create();

/* the velocity, but at least `shortest` long */
#define SET_RAY(ray, velocity, length, shortest) \
    length = (velocity).x * (velocity).x; \
    length += (velocity).y * (velocity).y; \
    length += (velocity).z * (velocity).z; \
    if (length < SQUARE(shortest)) { \
        length = square_root(length); \
        if (length < 1e-6f) { \
            ray = vec_zero; \
        } else { \
            ray.x = (velocity).x / length * shortest; \
            ray.y = (velocity).y / length * shortest; \
            ray.z = (velocity).z / length * shortest; \
        } \
    } else { \
        ray.x = (velocity).x; \
        ray.y = (velocity).y; \
        ray.z = (velocity).z; \
    }

#define BOUNCE(vehicle, car, ray, time, amount) \
    if (VEC_DOT(ray, ray) > 1e-6f) { \
        Vec normal, unused[2]; \
        Vehicle *solid; \
        if (ground_hit_line(&(vehicle)->position, &ray, &time, &normal, &solid, FACES_FOR_SHOTS)) { \
            amount = VEC_DOT((car)->velocity, normal) * -2.0f; \
            (car)->velocity.x += amount * normal.x; \
            (car)->velocity.y += amount * normal.y; \
            (car)->velocity.z += amount * normal.z; \
            amount = 1.0f - time; \
            (vehicle)->position.x = (vehicle)->position.x + (car)->velocity.x * time \
                + amount * (car)->velocity.x; \
            (vehicle)->position.y = (vehicle)->position.y + (car)->velocity.y * time \
                + amount * (car)->velocity.y; \
            (vehicle)->position.z = (vehicle)->position.z + (car)->velocity.z * time \
                + amount * (car)->velocity.z; \
        } else { \
            VEC_INC((vehicle)->position, (car)->velocity); \
        } \
    }

Vec car_up_vector = { 0.0f, 1.0f, 0.0f };

void car_update(Vehicle *vehicle)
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
    static const f32 power[2] = { 3.8f, 3.0f };
    static const Angles spin[2] = { { 546, 364, 182 }, { 546, 364, 182 } };
    static const f32 car_unused_rates[12] = {
        0.99f, 0.96f, 0.99f, 0.97f, 0.95f, 0.98f, 0.95f, 0.97f, 0.99f, 0.96f, 0.96f, 0.94f
    };
    Car *car = vehicle->task.memory;
    f32 distance;

    switch (car->state) {
    case CAR_ON_ROAD: {
        Angles16 rotation;
        Vec scale;
        Vec way;
        f32 ahead;
        f32 view;

        car->time = motion_read_object(car->motion, car->time, 1.0f, &vehicle->position, &rotation, &scale);
        vehicle->rotation.x = rotation.x;
        vehicle->rotation.y = rotation.y;
        vehicle->rotation.z = rotation.z;

        VEC_SUB(way, camera.position, vehicle->position);
        distance = VEC_DOT(way, way);
        ahead = VEC_DOT(way, camera_direction);
        view = ahead * ahead;
        if (ahead < 0.0f)
            view *= -1.0f;

        if (view <= -(distance * (0.7 * 0.7)))
            if (distance < SQUARE(500.0f)) {
                vehicle->map = car->map;
                vehicle->mesh = car->mesh;
                if (vehicle->health > 0)
                    return;
                if (car->unbreakable)
                    return;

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
                smoke_column_create(&vehicle->position, &car_up_vector,
                    (f32)random_range(0, 100) / 300.0 + 0.8, 1500);
                score_add(vehicle->player, 50, &vehicle->position);
                return;
            }

        vehicle->map = 0;
        vehicle->mesh = 0;
        car->turn += 18204;
        break;
    }

    case CAR_FLYING: {
        Vec ray;
        f32 time;

        SET_RAY(ray, car->velocity, time, 45.0f);
        BOUNCE(vehicle, car, ray, time, distance);
        VEC_INC(vehicle->rotation, car->spin);
        car->velocity.y += VEHICLE_GRAVITY * FRAME_SECONDS * FRAME_SECONDS;
        car->velocity.x *= 0.96f;
        car->velocity.y *= 0.96f;
        car->timer++;
        if (vehicle->position.y < 0.0f || car->timer > 60)
            car->state++;
        break;
    }

    case CAR_GONE:
        vehicle->map = 0;
        vehicle->mesh = 0;
        vehicle->flags |= VEHICLE_HIDDEN;
        break;
    }
}

void car_draw(Vehicle *vehicle)
{
    Car *car;
    Vec way;
    f32 distance;
    f32 ahead;
    f32 view;

    VEC_SUB(way, camera.position, vehicle->position);
    distance = VEC_DOT(way, way);
    ahead = VEC_DOT(way, camera_direction);
    view = ahead * ahead;
    if (ahead < 0.0f)
        view *= -1.0f;
    if (!(view <= -(distance * (0.7 * 0.7))) && !(distance < SQUARE(100.0f)))
        return;

    car = vehicle->task.memory;
    switch (car->state) {
    case CAR_ON_ROAD:
        VEHICLE_ENTER(vehicle);
        if (distance > SQUARE(800.0f)) {
            model_draw_far(car->far);
        } else if (distance > SQUARE(300.0f)) {
            model_draw(car->middle);
        } else {
            model_draw(car->body);
            model_draw(car->glass);
            CAR_DRAW_WHEELS(car);
        }
        mat_pop();
        break;

    case CAR_FLYING:
        VEHICLE_ENTER(vehicle);
        model_draw(car->body);
        CAR_DRAW_WHEELS(car);
        mat_pop();
        break;
    }
}

Vehicle *car_setup(Vehicle *vehicle, const MotionData *motion, f32 time, const CarModels *models,
    const Vec *front_place, const Vec *rear_place, const ShapeMap *map, const MeshFace *mesh)
{
    Car *car;
    u32 kind;
    Vec unused;

    car = heap_alloc(sizeof(Car));
    car->next = 0;
    vehicle->task.memory = car;
    car->body = models->body;
    car->middle = models->middle;
    car->far = models->far;
    car->front_wheel = models->front_wheel;
    car->rear_wheel = models->rear_wheel;
    car->glass = models->glass;
    kind = models->kind;
    if (kind > 2)
        kind = 2;
    car->kind = kind;
    car->unbreakable = models->unbreakable;
    car->front_place = *front_place;
    car->rear_place = *rear_place;
    car->time = time;
    car->motion = motion;
    car->map = map;
    car->mesh = mesh;
    car->state = CAR_ON_ROAD;

    mat_push_unit();
    mat_store(&car_last_matrix);
    mat_pop();
    return vehicle;
}

void parked_car_update(Vehicle *vehicle)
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
    static const f32 power[2] = { 3.2f, 3.0f };
    static const Angles spin[2] = { { 273, 200, 182 }, { 273, 218, 182 } };
    static const f32 parked_car_unused_rates[12] = {
        0.95f, 0.99f, 0.93f, 0.97f, 0.93f, 0.96f, 0.97f, 0.94f, 0.97f, 0.99f, 0.95f, 0.95f
    };
    Car *car = vehicle->task.memory;
    Angles16 unused_rotation;
    Vec unused_scale;
    f32 distance;

    switch (car->state) {
    case PARKED_START:
        car->state++;

    case PARKED_STANDING: {
        Vec way;
        f32 ahead;
        f32 view;

        VEC_SUB(way, camera.position, vehicle->position);
        distance = VEC_DOT(way, way);
        ahead = VEC_DOT(way, camera_direction);
        view = ahead * ahead;
        if (ahead < 0.0f)
            view *= -1.0f;

        if (view <= -(distance * (0.7 * 0.7)))
            if (distance < SQUARE(500.0f)) {
                vehicle->map = car->map;
                vehicle->mesh = car->mesh;
                if (vehicle->health > 0)
                    return;
                if (car->unbreakable)
                    return;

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
                smoke_column_create(&vehicle->position, &car_up_vector,
                    (f32)random_range(0, 100) / 300.0 + 0.8, 1500);
                score_add(vehicle->player, 50, &vehicle->position);
                return;
            }

        vehicle->map = 0;
        vehicle->mesh = 0;
        break;
    }

    case PARKED_FLYING: {
        Vec ray;
        f32 time;

        SET_RAY(ray, car->velocity, time, 50.0f);
        BOUNCE(vehicle, car, ray, time, distance);
        VEC_INC(vehicle->rotation, car->spin);
        car->velocity.y += VEHICLE_GRAVITY * FRAME_SECONDS * FRAME_SECONDS;
        car->velocity.x *= 0.98f;
        car->velocity.z *= 0.98f;
        car->timer++;
        if (vehicle->position.y < 0.0f || car->timer > 60)
            car->state++;
        break;
    }

    case PARKED_GONE:
        vehicle->map = 0;
        vehicle->mesh = 0;
        vehicle->flags |= VEHICLE_HIDDEN;
        break;
    }
}

void parked_car_draw(Vehicle *vehicle)
{
    Vec way;
    f32 distance;
    f32 ahead;
    f32 view;
    ParkedCar *parked;

    VEC_SUB(way, camera.position, vehicle->position);
    distance = VEC_DOT(way, way);
    ahead = VEC_DOT(way, camera_direction);
    view = ahead * ahead;
    if (ahead < 0.0f)
        view *= -1.0f;
    if (!(view <= -(distance * (0.7 * 0.7))) && !(distance < SQUARE(100.0f)))
        return;

    parked = vehicle->task.memory;
    switch (parked->car.state) {
    case PARKED_STANDING:
        VEHICLE_ENTER(vehicle);
        if (parked->whole) {
            if (distance > SQUARE(800.0f)) {
                model_draw_far(parked->car.far);
            } else if (distance > SQUARE(300.0f)) {
                model_draw(parked->car.middle);
            } else {
                model_draw(parked->car.body);
                model_draw(parked->car.glass);
                CAR_DRAW_WHEELS(&parked->car);
            }
        } else if (distance < SQUARE(500.0f)) {
            model_draw(parked->car.body);
            model_draw(parked->car.glass);
        }
        mat_pop();
        break;

    case PARKED_FLYING:
        VEHICLE_ENTER(vehicle);
        model_draw(parked->car.body);
        mat_pop();
        break;
    }
}

Vehicle *parked_car_setup(Vehicle *vehicle, const MotionData *motion, f32 time, const CarModels *models,
    const Vec *front_place, const Vec *rear_place, const ShapeMap *map, const MeshFace *mesh)
{
    ParkedCar *parked;
    u32 kind;
    Vec unused;

    parked = heap_alloc(sizeof(ParkedCar));
    parked->car.next = 0;
    vehicle->task.memory = parked;
    parked->car.body = models->body;
    parked->car.middle = models->middle;
    parked->car.far = models->far;
    parked->car.front_wheel = models->front_wheel;
    parked->car.rear_wheel = models->rear_wheel;
    parked->car.glass = models->glass;
    kind = models->kind;
    if (kind > 2)
        kind = 2;
    parked->car.kind = kind;
    parked->car.unbreakable = models->unbreakable;
    parked->car.front_place = *front_place;
    parked->car.rear_place = *rear_place;
    parked->car.time = time;
    parked->car.motion = motion;
    parked->car.map = map;
    parked->car.mesh = mesh;
    parked->car.state = PARKED_START;
    parked->whole = 1;
    return vehicle;
}

void parked_car_set_whole(Vehicle *vehicle, s32 whole)
{
    ParkedCar *parked = vehicle->task.memory;

    parked->whole = whole;
}

void helicopter_update(Vehicle *vehicle)
{
    Helicopter *helicopter = vehicle->task.memory;
    Vec scale;
    Angles16 rotation;
    Vec rotor_position;
    Vec velocity;
    Angles spin;
    f32 time;
    f32 distance;

    if (helicopter->broken)
        return;

    if (vehicle->health <= 0) {
        VEHICLE_ENTER(vehicle);
        mat_translate(0.0f, 37.0f, -13.0f);
        mat_apply(vec_zero, &rotor_position);
        mat_pop();

        velocity = helicopter->velocity;
        velocity.y = -1.0f;
        spin.x = spin.y = spin.z = 0;
        shard_create(&vehicle->position, &vehicle->rotation, &velocity, &spin, helicopter->body, 60, 0);
        velocity = helicopter->velocity;
        spin.y = 4266;
        shard_create(&rotor_position, &vehicle->rotation, &velocity, &spin, helicopter->rotor, 60, 0);

        burning_wreck_create(&vehicle->position, &vehicle->rotation, &helicopter->velocity, 0, 1.1f);
        sound_play(SE_HELICOPTER_STOP);
        sound_play(SE_CAR_EXPLOSION);
        if (helicopter->wreck && helicopter->arrived) {
            helicopter->broken = 1;
            vehicle->map = helicopter->wreck_map;
            vehicle->mesh = helicopter->wreck_mesh;
        } else {
            vehicle_mark_removed(vehicle);
        }
        score_add(vehicle->player, 1000, &vehicle->position);
        player_hits_add(vehicle->player);
        return;
    }

    helicopter->velocity = vehicle->position;
    time = motion_read_object_smooth(helicopter->motion, helicopter->time, helicopter->speed,
        &vehicle->position, &rotation, &scale);
    VEC_SUB(helicopter->velocity, vehicle->position, helicopter->velocity);
    vehicle->rotation.x = rotation.x;
    vehicle->rotation.y = rotation.y;
    vehicle->rotation.z = rotation.z;
    helicopter->rotor_turn += 23.2 * FRAME_SECONDS;
    helicopter->tail_turn += 22.2 * FRAME_SECONDS;

    distance = vec_distance_squared(&player_position, &vehicle->position);
    if (!(helicopter->sound & ENGINE_ON)) {
        if (distance < SQUARE(500.0f)) {
            sound_play(SE_HELICOPTER_NEAR);
            helicopter->sound = ENGINE_ON;
        }
    } else if (!(helicopter->sound & ENGINE_OFF)) {
        if (distance > SQUARE(600.0f)) {
            sound_play(SE_HELICOPTER_STOP);
            helicopter->sound |= ENGINE_OFF;
        }
    }

    if (helicopter->time > time) {
        helicopter->arrived = 1;
        if (helicopter->can_leave && !helicopter->can_leave())
            return;
        vehicle_mark_removed(vehicle);
        sound_play(SE_HELICOPTER_STOP);
        return;
    }
    helicopter->time = time;
}

void helicopter_draw(Vehicle *vehicle)
{
    Helicopter *helicopter = vehicle->task.memory;

    if (view_has_point_or_near(&vehicle->position, -0.6f, 200.0f)) {
        if (helicopter->broken) {
            VEHICLE_ENTER(vehicle);
            model_draw(helicopter->wreck);
            mat_push();
            return;
        }
        VEHICLE_ENTER(vehicle);
        model_draw(helicopter->body);

        mat_push();
        mat_translate(0.0f, 37.0f, -13.0f);
        if (helicopter->rotor_turn != 0.0f)
            mat_rotate_y_radians(helicopter->rotor_turn);
        model_draw(helicopter->rotor);
        mat_pop();

        mat_translate(5.5f, 34.5f, 90.0f);
        if (helicopter->tail_turn != 0.0f)
            mat_rotate_x_radians(helicopter->tail_turn);
        model_draw(helicopter->tail);
        mat_pop();
    }
}

Vehicle *helicopter_setup(Vehicle *vehicle, const MotionData *motion, f32 time, f32 speed,
    s32 body, s32 rotor, s32 tail, const ShapeMap *map, const MeshFace *mesh,
    const ShapeMap *second_map, const MeshFace *second_mesh, const ShapeMap *third_map,
    const MeshFace *third_mesh)
{
    Helicopter *helicopter;

    helicopter = heap_alloc(sizeof(Helicopter));
    helicopter->next = 0;
    vehicle->task.memory = helicopter;
    vehicle->map = map;
    vehicle->mesh = mesh;
    helicopter->sound = 0;
    helicopter->motion = motion;
    helicopter->time = time;
    helicopter->speed = speed;
    helicopter->body = body;
    helicopter->wreck = 0;
    helicopter->rotor = rotor;
    helicopter->tail = tail;
    helicopter->rotor_turn = helicopter->tail_turn = 0.0f;
    helicopter->second_map = second_map;
    helicopter->third_map = third_map;
    helicopter->second_mesh = second_mesh;
    helicopter->third_mesh = third_mesh;
    helicopter->can_leave = 0;
    helicopter->broken = 0;
    helicopter->wreck_map = 0;
    helicopter->wreck_mesh = 0;
    helicopter->arrived = 0;
    return vehicle;
}

void helicopter_set_end_check(Vehicle *vehicle, s32 (*can_leave)(void))
{
    Helicopter *helicopter = vehicle->task.memory;

    helicopter->can_leave = can_leave;
}

void helicopter_set_wreck(Vehicle *vehicle, s32 wreck, const ShapeMap *map, const MeshFace *mesh)
{
    Helicopter *helicopter = vehicle->task.memory;

    helicopter->wreck = wreck;
    helicopter->wreck_map = map;
    helicopter->wreck_mesh = mesh;
}

void still_model_update(Vehicle *vehicle)
{
    StillModel *still = vehicle->task.memory;

    if (still->can_leave && still->can_leave())
        vehicle_mark_removed(vehicle);
}

void still_model_draw(Vehicle *vehicle)
{
    StillModel *still = vehicle->task.memory;

    if (view_has_point(&vehicle->position, -0.9f)) {
        VEHICLE_ENTER(vehicle);
        model_draw(still->model);
        mat_pop();
    }
}

Vehicle *still_model_setup(Vehicle *vehicle, s32 model, s32 (*can_leave)(void))
{
    StillModel *still;

    still = heap_alloc(sizeof(StillModel));
    still->next = 0;
    vehicle->task.memory = still;
    still->model = model;
    still->can_leave = can_leave;
    return vehicle;
}

void truck_update(Vehicle *vehicle)
{
    Truck *truck = vehicle->task.memory;

    if (truck->broken == 0) {
        if (vehicle->health <= 0) {
            explosion_create(&vehicle->position, &vec_zero, 1.0);
            sound_play(SE_TRUCK_EXPLOSION);
            blast_create(&vehicle->position, 8, 35.0f, 60.0f, vehicle->player);
            smoke_column_create(&vehicle->position, &car_up_vector,
                (f32)random_range(0, 100) / 300.0 + 0.8, 1500);
            truck->broken++;
            score_add(vehicle->player, 1000, &vehicle->position);
        }
    }
}

void truck_draw(Vehicle *vehicle)
{
    Truck *truck = vehicle->task.memory;

    if (view_has_point_or_near(&vehicle->position, -0.6f, 200.0f)) {
        VEHICLE_ENTER(vehicle);
        if (truck->broken == 0) {
            model_draw(truck->body);

            mat_push();
            mat_translate(0.0f, 4.7f, -19.5f);
            model_draw(truck->wheels);
            mat_pop();

            mat_push();
            mat_translate(0.0f, 4.7f, -5.3f);
            model_draw(truck->wheels);
            mat_pop();

            mat_push();
            mat_translate(0.0f, 4.7f, 8.8f);
            model_draw(truck->wheels);
            mat_pop();

            mat_translate(0.0f, 4.7f, 22.8f);
            model_draw(truck->wheels);
        } else {
            model_draw(truck->wreck);
        }
        mat_pop();
    }
}

Vehicle *truck_setup(Vehicle *vehicle, s32 body, s32 wreck, s32 wheels, const ShapeMap *map, const MeshFace *mesh)
{
    Truck *truck;

    truck = heap_alloc(sizeof(Truck));
    truck->next = 0;
    vehicle->task.memory = truck;
    vehicle->map = map;
    vehicle->mesh = mesh;
    truck->body = body;
    truck->wreck = wreck;
    truck->wheels = wheels;
    truck->broken = 0;
    return vehicle;
}
