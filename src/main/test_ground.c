#include "translate.h"
#include "matrix.h"
#include "vehicle.h"
#include "draw.h"
#include "ground.h"
#include "render.h"

#define MODEL_SWAYING_VEHICLE 1187

void demo_floor_draw(Vehicle *floor)
{
    mat_push_unit();
    mat_translate(0.0f, 0.0f, -60.0f);
    mat_scale(20.0f, 1.0f, 14.0f);
    node_draw_model(shape_addresses[SHAPE_GRAY_FLOOR], 0, 0);
    mat_pop();
    mat_push_unit();
    mat_translate(0.0f, 0.0f, 140.0f);
    mat_scale(20.0f, 1.0f, 6.0f);
    node_draw_model(shape_addresses[SHAPE_GREEN_FLOOR], 0, 0);
    mat_pop();
}

/* The result is not valid: the new vehicle is never stored. */
s32 demo_floor_create(void)
{
    Vehicle *vehicle;

    vehicle_create(VEHICLE_DEMO_FLOOR, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    if (vehicle)
        return vehicle->id;
    return 0;
}

void swaying_vehicle_draw(Vehicle *vehicle)
{
    mat_push_unit();
    TRANSLATE(vehicle->position);
    mat_multiply(&vehicle->matrix);
    model_draw(MODEL_SWAYING_VEHICLE);
    mat_pop();
}

void swaying_vehicle_update(Vehicle *vehicle)
{
    vehicle->sway += 32;
    vehicle->velocity.x = sin_angle((s16)vehicle->sway) / 4.0;
    vehicle->spin.y = 0.010466667f;
    if (vehicle->health < 0)
        vehicle->flags = VEHICLE_DELETE;
}

void test_ground_update(Vehicle *ground)
{
    ground->sway++;
}

void test_ground_draw(Vehicle *ground)
{
    mat_push_unit();
    mat_pop();
}

s32 test_ground_create(void)
{
    Vehicle *ground = vehicle_create(VEHICLE_TEST_GROUND, 0.0f, 0.0f, 0.0f, 0, 0, 0);

    if (ground)
        return ground->id;
    return 0;
}
