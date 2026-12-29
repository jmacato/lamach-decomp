#include "translate.h"
#include "boss.h"
#include "camera.h"
#include "vehicle.h"
#include "effect.h"
#include "game.h"
#include "path.h"
#include "model.h"
#include "matrix.h"
#include "draw.h"
#include "screen.h"
#include "stage.h"
#include "rom/collision.h"
#include "rom/culling.h"
#include "rom/motion.h"
#include "vector.h"

extern Vehicle *vegas_first_helicopters[4];
extern Vehicle *vegas_second_helicopters[4];
extern Vehicle *vegas_third_helicopters[3];
extern Vehicle *vegas_boss_helicopters[6];
extern Vehicle *vegas_trucks[2];

extern void tank_gun_setup();
extern Vehicle *tank_setup();
extern void tank_set_end_time();

enum {
    BLOCKS = 12,
    DOORS = 4,
    CAR_GROUPS = 6,
    OBJECT_KINDS = 3
};

/* Groups in the node list of the stage. */
enum { NODES_BACKGROUND = 0x6189C, NODES_STREET = 0x63D3A };

#define SETUP_HELICOPTER(helicopter, motion, speed) \
    helicopter_setup(helicopter, motion, 0.0f, speed, 2382, 5116, 5117, \
        helicopter_body_map, helicopter_body_mesh, \
        helicopter_rotor_map, helicopter_rotor_mesh, \
        helicopter_tail_rotor_map, helicopter_tail_rotor_mesh)

const s32 vegas_street_light_count = 58;
const Place vegas_street_lights[58] = {
    { { -195.0f, 120.0f, -2348.0f }, { 32768, 32768, -32768 } },
    { { -195.0f, 120.0f, -1848.0f }, { 32768, 32768, -32768 } },
    { { -195.0f, 120.0f, -1348.0f }, { 32768, 32768, -32768 } },
    { { -195.0f, 120.0f, -848.0f }, { 32768, 32768, -32768 } },
    { { -195.0f, 120.0f, -332.0f }, { 32768, 32768, -32768 } },
    { { -195.0f, 120.0f, 324.7349f }, { 32768, 32768, -32768 } },
    { { -195.0f, 120.0f, 848.0f }, { 32768, 32768, -32768 } },
    { { -195.0f, 120.0f, 1348.0f }, { 32768, 32768, -32768 } },
    { { -195.0f, 120.0f, 1848.0f }, { 32768, 32768, -32768 } },
    { { -195.0f, 120.0f, 2348.0f }, { 32768, 32768, -32768 } },
    { { -200.0f, 120.0f, 2836.0f }, { 32768, 32768, -32768 } },
    { { -195.0f, 120.0f, 3348.0f }, { 32768, 32768, -32768 } },
    { { -195.0f, 120.0f, 4348.0f }, { 32768, 32768, -32768 } },
    { { -195.0f, 120.0f, 4848.0f }, { 32768, 32768, -32768 } },
    { { -195.0f, 120.0f, 5348.0f }, { 32768, 32768, -32768 } },
    { { -195.0f, 120.0f, 5848.0f }, { 32768, 32768, -32768 } },
    { { 195.0f, 120.0f, 5848.0f }, { 32768, 32768, -32768 } },
    { { 195.0f, 120.0f, 5348.0f }, { 32768, 32768, -32768 } },
    { { 195.0f, 120.0f, 4348.0f }, { 32768, 32768, -32768 } },
    { { 223.0f, 120.0f, 3900.0f }, { 32768, 32768, -32768 } },
    { { 195.0f, 120.0f, 3348.0f }, { 32768, 32768, -32768 } },
    { { 195.0f, 120.0f, 2848.0f }, { 32768, 32768, -32768 } },
    { { 195.0f, 120.0f, 2348.0f }, { 32768, 32768, -32768 } },
    { { 223.0f, 120.0f, 1874.0f }, { 32768, 32768, -32768 } },
    { { 195.0f, 120.0f, 1348.0f }, { 32768, 32768, -32768 } },
    { { 195.0f, 120.0f, 848.0f }, { 32768, 32768, -32768 } },
    { { 195.0f, 120.0f, 325.0f }, { 32768, 32768, -32768 } },
    { { 195.0f, 120.0f, -332.0f }, { 32768, 32768, -32768 } },
    { { 195.0f, 120.0f, -848.0f }, { 32768, 32768, -32768 } },
    { { 195.0f, 120.0f, -1348.0f }, { 32768, 32768, -32768 } },
    { { 195.0f, 120.0f, -1848.0f }, { 32768, 32768, -32768 } },
    { { 195.0f, 120.0f, -2348.0f }, { 32768, 32768, -32768 } },
    { { -2350.0f, 120.0f, 195.0f }, { 32768, 32768, -32768 } },
    { { -1850.0f, 120.0f, 195.0f }, { 32768, 32768, -32768 } },
    { { -1350.0f, 120.0f, 195.0f }, { 32768, 32768, -32768 } },
    { { -850.0f, 120.0f, 195.0f }, { 32768, 32768, -32768 } },
    { { -335.0f, 120.0f, 195.0f }, { 32768, 32768, -32768 } },
    { { 335.0f, 120.0f, 195.0f }, { 32768, 32768, -32768 } },
    { { 850.0f, 120.0f, 195.0f }, { 32768, 32768, -32768 } },
    { { 1350.0f, 120.0f, 195.0f }, { 32768, 32768, -32768 } },
    { { 1850.0f, 120.0f, 195.0f }, { 32768, 32768, -32768 } },
    { { 2350.0f, 120.0f, 195.0f }, { 32768, 32768, -32768 } },
    { { 2350.0f, 120.0f, -195.0f }, { 32768, 32768, -32768 } },
    { { 1850.0f, 120.0f, -195.0f }, { 32768, 32768, -32768 } },
    { { 1350.0f, 120.0f, -195.0f }, { 32768, 32768, -32768 } },
    { { 850.0f, 120.0f, -195.0f }, { 32768, 32768, -32768 } },
    { { 335.0f, 120.0f, -195.0f }, { 32768, 32768, -32768 } },
    { { -335.0f, 120.0f, -195.0f }, { 32768, 32768, -32768 } },
    { { -850.0f, 120.0f, -195.0f }, { 32768, 32768, -32768 } },
    { { -1350.0f, 120.0f, -195.0f }, { 32768, 32768, -32768 } },
    { { -1850.0f, 120.0f, -195.0f }, { 32768, 32768, -32768 } },
    { { -2350.0f, 120.0f, -195.0f }, { 32768, 32768, -32768 } },
    { { -195.0f, 120.0f, 6848.0f }, { 32768, 32768, -32768 } },
    { { -195.0f, 120.0f, 7348.0f }, { 32768, 32768, -32768 } },
    { { 195.0f, 120.0f, 7848.0f }, { 32768, 32768, -32768 } },
    { { -195.0f, 120.0f, 7848.0f }, { 32768, 32768, -32768 } },
    { { 195.0f, 120.0f, 7348.0f }, { 32768, 32768, -32768 } },
    { { 195.0f, 120.0f, 6848.0f }, { 32768, 32768, -32768 } },
};

const s32 vegas_side_light_count = 9;
const Place vegas_side_lights[9] = {
    { { -413.44516f, 131.68958f, 1090.0039f }, { 0, 0, 0 } },
    { { -316.5952f, 131.68958f, 1600.0f }, { 0, 0, 0 } },
    { { -316.5952f, 131.68958f, 2600.0f }, { 0, 0, 0 } },
    { { -330.0f, 131.68958f, 3043.4583f }, { 0, 0, 0 } },
    { { -330.0f, 131.68958f, 3456.4375f }, { 0, 0, 0 } },
    { { 483.50452f, 131.68958f, 1790.02f }, { 0, 0, 0 } },
    { { 483.50452f, 131.68958f, 2609.9937f }, { 0, 0, 0 } },
    { { 460.0491f, 131.68958f, 4303.425f }, { 0, 0, 0 } },
    { { 489.92822f, 131.68958f, 5956.6104f }, { 0, 0, 0 } },
};

const s32 vegas_first_car_count = 8;
const Place vegas_first_cars[8] = {
    { { 196.79977f, 0.0f, -383.9535f }, { -32767, -18520, -32768 } },
    { { -416.25555f, 0.0f, 2933.9438f }, { 32768, 32768, -32768 } },
    { { 544.7925f, 0.0f, 4322.173f }, { 0, -16384, 0 } },
    { { -207.22615f, 0.0f, 1674.9435f }, { 32767, 16384, -32768 } },
    { { 548.5006f, 0.0f, 4995.234f }, { 32768, 32768, -32768 } },
    { { 2.857541f, 0.0f, 4149.9536f }, { 32767, 16384, -32768 } },
    { { 412.20734f, 0.0f, 3726.0327f }, { 32768, 32768, -32768 } },
    { { 340.84213f, 0.0f, 5865.1484f }, { 32768, 32768, -32768 } },
};

const s32 vegas_second_car_count = 8;
const Place vegas_second_cars[8] = {
    { { 368.95035f, 0.0f, 4524.7925f }, { 32768, 32768, -32768 } },
    { { -765.7789f, 0.0f, -202.72318f }, { 32768, 32768, -32768 } },
    { { 338.363f, 0.0f, 5505.229f }, { 0, 32767, 0 } },
    { { -206.14787f, 0.0f, 5659.5596f }, { 0, 16425, 0 } },
    { { -203.60957f, 0.0f, 505.51367f }, { 0, 16384, 0 } },
    { { 204.52881f, 0.0f, 1511.3835f }, { 0, -16384, 0 } },
    { { 378.86237f, 0.0f, 2625.2832f }, { 0, 32767, 0 } },
    { { 331.88617f, 0.0f, 2138.9575f }, { 32768, 32768, -32768 } },
};

const s32 vegas_third_car_count = 7;
const Place vegas_third_cars[7] = {
    { { -202.90799f, 0.0f, 4546.376f }, { 0, 16384, 0 } },
    { { 197.69897f, 0.0f, 5269.859f }, { -32767, -18019, -32768 } },
    { { 385.02966f, 0.0f, 6669.8926f }, { 0, -16384, 0 } },
    { { -384.90744f, 0.0f, 3775.9536f }, { 0, -32767, 0 } },
    { { 203.58792f, 0.0f, 1025.398f }, { 0, -16384, 0 } },
    { { -207.72725f, 0.0f, 3385.7336f }, { 0, 16384, 0 } },
    { { 332.92984f, 0.0f, 2379.6992f }, { 32768, 32768, -32768 } },
};

const s32 vegas_fourth_car_count = 9;
const Place vegas_fourth_cars[9] = {
    { { 504.90692f, 0.0f, 4101.4985f }, { 0, 16384, 0 } },
    { { -205.15813f, 0.0f, 4060.5396f }, { 0, 16384, 0 } },
    { { -458.52975f, 0.0f, 3755.1477f }, { 0, 28700, 0 } },
    { { 206.75499f, 0.0f, 3317.377f }, { 0, -16384, 0 } },
    { { 204.0327f, 0.0f, 463.95862f }, { -32767, -18386, -32768 } },
    { { 466.27228f, 0.0f, -206.35567f }, { 32768, 32768, -32768 } },
    { { 335.57455f, 0.0f, 2180.2134f }, { 0, 32767, 0 } },
    { { 24.144127f, 0.0f, 3112.8562f }, { 0, -17230, 0 } },
    { { -84.84126f, 0.0f, -38.541557f }, { -32768, -31015, -32768 } },
};

const s32 vegas_fifth_car_count = 8;
const Place vegas_fifth_cars[8] = {
    { { 204.0697f, 0.0f, 965.8578f }, { 0, -16384, 0 } },
    { { -87.399734f, 0.0f, 5973.7285f }, { 0, 17627, 0 } },
    { { 334.35846f, 0.0f, 2017.8137f }, { 0, 32767, 0 } },
    { { -410.40378f, 0.0f, 203.31018f }, { 0, 32767, 0 } },
    { { 353.00058f, 0.0f, 206.60846f }, { 0, -32538, 0 } },
    { { -203.13776f, 0.0f, 1255.7263f }, { 0, 16384, 0 } },
    { { 325.80188f, 0.0f, 2300.045f }, { 32768, 32768, -32768 } },
    { { 198.23453f, 0.0f, -449.74237f }, { -32767, -16496, -32768 } },
};

const s32 vegas_sixth_car_count = 8;
const Place vegas_sixth_cars[8] = {
    { { 329.54095f, 0.0f, 2059.3f }, { 32768, 32768, -32768 } },
    { { 29.21585f, 0.0f, 1974.2574f }, { 32767, 28345, -32768 } },
    { { -256.98138f, 0.0f, 2901.2454f }, { 32767, 27511, -32768 } },
    { { -202.30925f, 0.0f, 4649.352f }, { 0, 16384, 0 } },
    { { 208.52664f, 0.0f, 3018.825f }, { 0, -16384, 0 } },
    { { -205.11717f, 0.0f, 574.76953f }, { 0, 16384, 0 } },
    { { 373.97928f, 0.0f, 4584.7324f }, { 0, 32767, 0 } },
    { { -245.9433f, 0.0f, -94.10426f }, { -32768, -31328, -32768 } },
};

const Vec vegas_block_places[12] = {
    { 0.0f, 0.0f, -1000.0f },
    { -500.0f, 0.0f, 1715.0f },
    { -430.0f, 0.0f, 3330.0f },
    { -800.0f, 0.0f, 4950.0f },
    { -850.0f, 0.0f, 6860.0f },
    { 0.0f, 0.0f, 7700.0f },
    { 0.0f, 0.0f, 0.0f },
    { 730.0f, 0.0f, 1000.0f },
    { 450.0f, 0.0f, 2220.0f },
    { 585.0f, 0.0f, 3200.0f },
    { 575.0f, 0.0f, 4930.0f },
    { 670.0f, 0.0f, 6844.0f },
};
const s32 vegas_near_blocks[12] = {
    0x623E8, 0x627F6, 0x6291C, 0x62B5A, 0x62C82, 0x63140, 0x633F2, 0x63686,
    0x63712, 0x637B0, 0x63982, 0x63B56,
};
const s32 vegas_far_blocks[12] = {
    0x64072, 0x6428E, 0x6430E, 0x644CE, 0x6457C, 0x64758, 0x647E2, 0x649CE,
    0x64A26, 0x64AA2, 0x64B94, 0x64D00,
};

void vegas_ground_draw(Vehicle *ground)
{
    s32 i;
    f32 x, z;
    f32 distance;
    f32 view_limit;

    mat_push();
    mat_translate(0.0f, 0.0f, 0.0f);

    mat_push();
    mat_rotate_y(0x293E);
    model_draw_address(NODES_BACKGROUND);
    mat_pop();
    model_draw_address(NODES_STREET);

    mat_push();
    mat_translate(-463.503f, 197.1611f, 983.872f);
    mat_rotate_y(0x4000);
    mat_rotate_x(0x4000);
    mat_scale(30.1419f, 1.0f, 8.611f);
    model_draw(1184);
    mat_pop();

    for (i = 0; i < BLOCKS; i++) {
        x = camera.position.x - vegas_block_places[i].x;
        z = camera.position.z - vegas_block_places[i].z;
        distance = x * x + z * z;
        if (distance > SQUARE(5000.0f))
            view_limit = -0.5f;
        else if (distance > SQUARE(4000.0f))
            view_limit = -0.3f;
        else if (distance > SQUARE(3000.0f))
            view_limit = -0.28f;
        else if (distance > SQUARE(2000.0f))
            view_limit = -0.25f;
        else
            view_limit = 0.0f;

        if (view_has_point_xz_or_near(&vegas_block_places[i], view_limit, 1600.0f)) {
            if (distance < SQUARE(4000.0f)) {
                if (distance < SQUARE(3000.0f)) {
                    if (distance < SQUARE(1800.0f))
                        model_draw_address(vegas_near_blocks[i]);
                    else
                        model_draw_address(vegas_far_blocks[i]);
                } else {
                    model_draw_address(vegas_far_blocks[i]);
                }
            }
        }
    }
    mat_pop();
}

void vegas_create_street_lights(void)
{
    s32 i;

    for (i = 0; i < vegas_street_light_count; i++)
        billboard_create(3446, &vegas_street_lights[i].position, -0.8f);
    for (i = 0; i < vegas_side_light_count; i++)
        billboard_create(3447, &vegas_side_lights[i].position, -0.8f);
}

const s32 vegas_door_models[4] = { 5112, 5113, 5114, 5115 };
const MotionData *vegas_door_motions[4] = {
    la_door_motion_0, la_door_motion_1, la_door_motion_2, la_door_motion_3
};
const ShapeMap *vegas_door_maps[4] = {
    helicopter_hatch_0_map, helicopter_hatch_1_map, helicopter_hatch_2_map, helicopter_hatch_3_map
};
const MeshFace *vegas_door_meshes[4] = {
    helicopter_hatch_0_mesh, helicopter_hatch_1_mesh, helicopter_hatch_2_mesh, helicopter_hatch_3_mesh
};

void vegas_first_helicopter_1_stop(Vehicle *helicopter)
{
    vegas_first_helicopters[0] = 0;
}

void vegas_first_helicopter_2_stop(Vehicle *helicopter)
{
    vegas_first_helicopters[1] = 0;
}

void vegas_first_helicopter_3_stop(Vehicle *helicopter)
{
    vegas_first_helicopters[2] = 0;
}

void vegas_first_helicopter_4_stop(Vehicle *helicopter)
{
    vegas_first_helicopters[3] = 0;
}

void (*vegas_first_stops[4])(Vehicle *) = {
    vegas_first_helicopter_1_stop,
    vegas_first_helicopter_2_stop,
    vegas_first_helicopter_3_stop,
    vegas_first_helicopter_4_stop
};
const MotionData *vegas_first_motions[4] = {
    vegas_first_motion_0, vegas_first_motion_1, vegas_first_motion_2, vegas_first_motion_3
};

Vehicle **vegas_create_first_helicopters(s32 (*is_open)(void), f32 speed)
{
    s32 i, j;
    Vehicle *helicopter;

    for (i = 0; i < 4; i++) {
        helicopter = vehicle_create(VEHICLE_HELICOPTER, 0.0f, 0.0f, 0.0f, 0, 0, 0);
        helicopter->stop = vegas_first_stops[i];
        vegas_first_helicopters[i] = helicopter;
        SETUP_HELICOPTER(helicopter, vegas_first_motions[i], speed);
        for (j = 0; j < DOORS; j++)
            hatch_init(vehicle_create(VEHICLE_HATCH, 0.0f, 0.0f, 0.0f, 0, 0, 0), helicopter, is_open,
                vegas_door_models[j], vegas_door_motions[j], vegas_door_maps[j], vegas_door_meshes[j]);
    }
    return vegas_first_helicopters;
}

void vegas_second_helicopter_1_stop(Vehicle *helicopter)
{
    vegas_second_helicopters[0] = 0;
}

void vegas_second_helicopter_2_stop(Vehicle *helicopter)
{
    vegas_second_helicopters[1] = 0;
}

void vegas_second_helicopter_3_stop(Vehicle *helicopter)
{
    vegas_second_helicopters[2] = 0;
}

void vegas_second_helicopter_4_stop(Vehicle *helicopter)
{
    vegas_second_helicopters[3] = 0;
}

void (*vegas_second_stops[4])(Vehicle *) = {
    vegas_second_helicopter_1_stop,
    vegas_second_helicopter_2_stop,
    vegas_second_helicopter_3_stop,
    vegas_second_helicopter_4_stop
};
const MotionData *vegas_second_motions[4] = {
    vegas_second_motion_0, vegas_second_motion_1, vegas_second_motion_2, vegas_second_motion_3
};

Vehicle **vegas_create_second_helicopters(s32 (*is_open)(void), f32 speed)
{
    s32 i, j;
    Vehicle *helicopter;

    for (i = 0; i < 4; i++) {
        helicopter = vehicle_create(VEHICLE_HELICOPTER, 0.0f, 0.0f, 0.0f, 0, 0, 0);
        helicopter->stop = vegas_second_stops[i];
        vegas_second_helicopters[i] = helicopter;
        SETUP_HELICOPTER(helicopter, vegas_second_motions[i], speed);
        for (j = 0; j < DOORS; j++)
            hatch_init(vehicle_create(VEHICLE_HATCH, 0.0f, 0.0f, 0.0f, 0, 0, 0), helicopter, is_open,
                vegas_door_models[j], vegas_door_motions[j], vegas_door_maps[j], vegas_door_meshes[j]);
    }
    return vegas_second_helicopters;
}

void vegas_third_helicopter_1_stop(Vehicle *helicopter)
{
    vegas_third_helicopters[0] = 0;
}

void vegas_third_helicopter_2_stop(Vehicle *helicopter)
{
    vegas_third_helicopters[1] = 0;
}

void vegas_third_helicopter_3_stop(Vehicle *helicopter)
{
    vegas_third_helicopters[2] = 0;
}

void (*vegas_third_stops[3])(Vehicle *) = {
    vegas_third_helicopter_1_stop,
    vegas_third_helicopter_2_stop,
    vegas_third_helicopter_3_stop
};
const MotionData *vegas_third_motions[3] = { vegas_third_motion_0, vegas_third_motion_1, vegas_third_motion_2 };

Vehicle **vegas_create_third_helicopters(s32 (*is_open)(void), f32 speed)
{
    s32 i, j;
    Vehicle *helicopter;

    for (i = 0; i < 3; i++) {
        helicopter = vehicle_create(VEHICLE_HELICOPTER, 0.0f, 0.0f, 0.0f, 0, 0, 0);
        helicopter->stop = vegas_third_stops[i];
        vegas_third_helicopters[i] = helicopter;
        SETUP_HELICOPTER(helicopter, vegas_third_motions[i], speed);
        for (j = 0; j < DOORS; j++)
            hatch_init(vehicle_create(VEHICLE_HATCH, 0.0f, 0.0f, 0.0f, 0, 0, 0), helicopter, is_open,
                vegas_door_models[j], vegas_door_motions[j], vegas_door_maps[j], vegas_door_meshes[j]);
    }
    return vegas_third_helicopters;
}

void vegas_boss_helicopter_1_stop(Vehicle *helicopter)
{
    vegas_boss_helicopters[0] = 0;
}

void vegas_boss_helicopter_2_stop(Vehicle *helicopter)
{
    vegas_boss_helicopters[1] = 0;
}

void vegas_boss_helicopter_3_stop(Vehicle *helicopter)
{
    vegas_boss_helicopters[2] = 0;
}

void vegas_boss_helicopter_4_stop(Vehicle *helicopter)
{
    vegas_boss_helicopters[3] = 0;
}

void vegas_boss_helicopter_5_stop(Vehicle *helicopter)
{
    vegas_boss_helicopters[4] = 0;
}

void vegas_boss_helicopter_6_stop(Vehicle *helicopter)
{
    vegas_boss_helicopters[5] = 0;
}

void (*vegas_boss_stops[6])(Vehicle *) = {
    vegas_boss_helicopter_1_stop,
    vegas_boss_helicopter_2_stop,
    vegas_boss_helicopter_3_stop,
    vegas_boss_helicopter_4_stop,
    vegas_boss_helicopter_5_stop,
    vegas_boss_helicopter_6_stop
};
const s32 vegas_boss_door_models[4] = { 5112, 5113, 5114, 5115 };
const MotionData *vegas_boss_door_motions[4] = {
    la_door_motion_0, la_door_motion_1, la_door_motion_2, la_door_motion_3
};
const MotionData *vegas_boss_motions[6] = {
    vegas_boss_motion_0, vegas_boss_motion_1, vegas_boss_motion_2, vegas_boss_motion_3,
    vegas_boss_motion_4, vegas_boss_motion_5,
};

Vehicle **vegas_create_boss_helicopters(s32 (*is_open)(void), f32 speed)
{
    s32 i, j;
    Vehicle *helicopter;

    for (i = 0; i < 5; i++) {
        helicopter = vehicle_create(VEHICLE_HELICOPTER, 0.0f, 0.0f, 0.0f, 0, 0, 0);
        helicopter->stop = vegas_boss_stops[i];
        vegas_boss_helicopters[i] = helicopter;
        SETUP_HELICOPTER(helicopter, vegas_boss_motions[i], speed);
        for (j = 0; j < DOORS; j++)
            hatch_init(vehicle_create(VEHICLE_HATCH, 0.0f, 0.0f, 0.0f, 0, 0, 0), helicopter, is_open,
                vegas_boss_door_models[j], vegas_boss_door_motions[j], 0, 0);
    }
    return vegas_boss_helicopters;
}

const s32 vegas_car_models[6][7] = {
    { 5092, 5095, 5095, 5099, 5101, 5098, 0 },
    { 5093, 5096, 5096, 5099, 5101, 5098, 0 },
    { 5094, 5097, 5097, 5099, 5101, 5098, 0 },
    { 5102, 5105, 5105, 5109, 5111, 5108, 0 },
    { 5103, 5106, 5106, 5109, 5111, 5108, 0 },
    { 5104, 5107, 5107, 5109, 5111, 5108, 0 },
};
const Vec vegas_front_wheel_places[6] = {
    { 17.4f, 2.8f, 0.0f },
    { 17.4f, 2.8f, 0.0f },
    { 17.4f, 2.8f, 0.0f },
    { 17.4f, 2.8f, 0.0f },
    { 17.4f, 2.8f, 0.0f },
    { 17.4f, 2.8f, 0.0f },
};
const Vec vegas_rear_wheel_places[6] = {
    { -14.5f, 2.8f, 0.0f },
    { -14.5f, 2.8f, 0.0f },
    { -14.5f, 2.8f, 0.0f },
    { -12.6f, 2.8f, 0.0f },
    { -12.6f, 2.8f, 0.0f },
    { -12.6f, 2.8f, 0.0f },
};
const ShapeMap *vegas_car_maps[6] = {
    car_0_map, car_0_map, car_0_map, car_1_map,
    car_1_map, car_1_map,
};
const MeshFace *vegas_car_meshes[6] = {
    car_0_mesh, car_0_mesh, car_0_mesh, car_1_mesh,
    car_1_mesh, car_1_mesh,
};
const s32 *vegas_car_counts[6] = {
    &vegas_first_car_count, &vegas_second_car_count, &vegas_third_car_count,
    &vegas_fourth_car_count, &vegas_fifth_car_count, &vegas_sixth_car_count
};
const Place *vegas_car_places[6] = {
    vegas_first_cars, vegas_second_cars, vegas_third_cars,
    vegas_fourth_cars, vegas_fifth_cars, vegas_sixth_cars
};

void vegas_create_parked_cars(Vehicle *parent)
{
    s32 i, j;
    s32 count;
    const Place *place;
    Vehicle *car;

    for (i = 0; i < CAR_GROUPS; i++) {
        place = vegas_car_places[i];
        count = *vegas_car_counts[i];
        for (j = 0; j < count; j++, place++) {
            car = vehicle_create(VEHICLE_STREET_CAR, AT_PLACE(place));
            car->parent = (Actor *)parent;
            street_car_setup(car, vegas_car_models[i], &vegas_front_wheel_places[i],
                &vegas_rear_wheel_places[i], vegas_car_maps[i], vegas_car_meshes[i]);
        }
    }
}

const s32 vegas_object_shapes[3] = { 0x7A0FC3, 0x7A1577, 0x7A17FB };
const s32 vegas_object_radii[3] = { 4079, 3449, 3476 };
const Polygon *const vegas_object_polygons[3] = { vegas_prop_0, vegas_prop_1, vegas_prop_2 };
const s32 vegas_object_sizes[3] = { 1196, 920, 966 };

void vegas_create_random_objects(Vehicle *parent)
{
    s32 i, j;
    f32 x, z;
    Vehicle *object;

    for (i = 0; i < OBJECT_KINDS; i++) {
        for (j = 0; j < 20; j++) {
            x = random_range(-300, 300);
            z = random_range(0, 3000);
            object = vehicle_create(VEHICLE_BREAKABLE, x, 0.0f, z, 0, random_range(-16384, 16384), 0);
            object->map = glass_map;
            object->mesh = glass_mesh;
            object->parent = (Actor *)parent;
            breakable_init(object, vegas_object_shapes[i], vegas_object_polygons[i], vegas_object_radii[i],
                vegas_object_sizes[i], BREAKABLE_BREAK, 0, 0);
        }
    }
}

const s32 vegas_left_tracks[16] = {
    3294, 3295, 3296, 3297, 3298, 3299, 3300, 3301,
    3302, 0, 0, 0, 0, 0, 0, 0,
};
const s32 vegas_right_tracks[16] = {
    3303, 3304, 3305, 3306, 3307, 3308, 3309, 3310,
    3311, 0, 0, 0, 0, 0, 0, 0,
};
const f32 vegas_tank_rates[4] = { 0.5f, 0.5f, 0.5f, 0.5f };
const Vec vegas_turret_places[5] = {
    { 0.0f, 23.0f, -15.0f },
    { 0.0f, 23.0f, -15.0f },
    { 0.0f, 23.0f, -15.0f },
    { 0.0f, 23.0f, -15.0f },
    { 0.0f, 23.0f, -15.0f },
};
const Vec vegas_gun_places[5] = {
    { 0.0f, 7.5f, 30.0f },
    { 0.0f, 7.5f, 30.0f },
    { 0.0f, 7.5f, 30.0f },
    { 0.0f, 7.5f, 30.0f },
    { 0.0f, 7.5f, 30.0f },
};
const s32 vegas_tank_bodies[5] = { 4689, 4689, 4689, 5121, 5121 };
const s32 vegas_tank_turrets[5] = { 4690, 4690, 4690, 5122, 5122 };
const s32 vegas_tank_guns[5] = { 4691, 4691, 4691, 5123, 5123 };
const s32 vegas_tank_wrecks[5] = { 4693, 4693, 4693, 5125, 5125 };
const s32 vegas_tank_shadows[5] = { 4692, 4692, 4692, 5124, 5124 };
const f32 vegas_tank_end_times[5] = { 600.0f, 290.0f, 200.0f, 99999.0f, 99999.0f };
const MotionData *vegas_tank_motions[4] = {
    vegas_tank_motion_0, vegas_tank_motion_1, vegas_tank_motion_2, vegas_tank_motion_3
};

s32 vegas_has_boss_started(void)
{
    if (stage_number == STAGE_LAS_VEGAS)
        return vegas_boss_started;
    return 0;
}

Vehicle *vegas_create_tank(s32 number)
{
    Vehicle *tank, *turret, *gun;

    number = MAX(MIN(3, number), 0);
    tank = vehicle_create(VEHICLE_TANK, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    turret = vehicle_create(VEHICLE_TANK_TURRET, vegas_turret_places[number].x, vegas_turret_places[number].y,
        vegas_turret_places[number].z, 0, 0, 0);
    gun = vehicle_create(VEHICLE_TANK_GUN, vegas_gun_places[number].x, vegas_gun_places[number].y,
        vegas_gun_places[number].z, 0, 0, 0);

    if (stage_number == STAGE_LAS_VEGAS) {
        tank_setup(tank, vegas_tank_bodies[number], vegas_tank_shadows[number], vegas_tank_wrecks[number],
            vegas_tank_rates[number], vegas_left_tracks, vegas_right_tracks, turret, gun, 0,
            vegas_tank_motions[number], tank_wreck_map, tank_wreck_mesh, vegas_has_boss_started);
        tank_set_end_time(tank, vegas_tank_end_times[number]);
    } else {
        tank_setup(tank, vegas_tank_bodies[number], vegas_tank_shadows[number], vegas_tank_wrecks[number],
            vegas_tank_rates[number], 0, 0, turret, gun, 0,
            vegas_tank_motions[number], tank_wreck_map, tank_wreck_mesh, vegas_has_boss_started);
    }
    tank_turret_setup(turret, vegas_tank_turrets[number], gun, tank);
    tank_gun_setup(gun, vegas_tank_guns[number], turret, 58.5f);
    boss_create(tank->position.x, tank->position.y, tank->position.z, 0, 0, 0, 0, BOSS_VEHICLE)->parent =
        (Actor *)turret;
    return tank;
}

void vegas_create_trucks(void)
{
    Vehicle *truck;

    truck = vehicle_create(VEHICLE_TRUCK, -73.0f, 0.0f, 2623.0f, 0, -22937, 0);
    vegas_trucks[0] = truck;
    truck_setup(truck, 5118, 5119, 5120, truck_map, truck_mesh);
    truck = vehicle_create(VEHICLE_TRUCK, -126.0f, 0.0f, 2556.0f, 0, -11832, 0);
    vegas_trucks[1] = truck;
    truck_setup(truck, 5118, 5119, 5120, truck_map, truck_mesh);
}

char *vegas_briefing = "$2DATE:08 AUGUST 2025\nTIME OVER TARGET: 23:45HOURS\n\nOPERATION TIME LIMIT 000SEC$6";

void vegas_show_briefing(void)
{
    if (game_state == GAME_PLAY) {
        vegas_briefing[73] = time_limit / 6000 + '0';
        vegas_briefing[74] = time_limit / 600 % 10 + '0';
        vegas_briefing[75] = time_limit / 60 % 10 + '0';
        stage_title_job_create(3, 15, 1);
        fade_from_black_start(2, 0.7f);
        text_job_create(14, 26, vegas_briefing, 1)->wait = 30;
    }
}
