#include "translate.h"
#include "vehicle.h"
#include "effect.h"
#include "game.h"
#include "model.h"
#include "matrix.h"
#include "draw.h"
#include "screen.h"
#include "stage.h"
#include "rom/collision.h"
#include "rom/culling.h"
#include "rom/motion.h"

enum {
    MODEL_WARSHIP = 6391,
    MODEL_WARSHIP_FAR,
    MODEL_WARSHIP_NUMBER = 6413
};

/* Groups in the node list of the stage. */
enum {
    NODES_BACKGROUND = 0x60636,
    NODES_BETWEEN_TOWERS = 0x60776,
    NODES_LARGE_TOWER = 0x607A4,
    NODES_LARGE_TOWER_FAR = 0x607C6,
    NODES_SMALL_TOWER = 0x607DE,
    NODES_SMALL_TOWER_FAR = 0x607F6,
    NODES_ISLAND = 0x609C6
};

#define GUNS 4
#define BODIES 8
#define BLOCKS 9
#define BLOCK_KINDS 3

#define AT_CENTER 0.0f, 0.0f, 0.0f, 0, 0, 0

#define CREATE_TOWER(x, z, near_model, far_model) { \
    tower = vehicle_create(VEHICLE_SCENERY, x, 20.0f, z, 0, 0, 0); \
    scenery_vehicle_setup(tower, 0, 0, near_model, -0.7f, 0); \
    scenery_vehicle_set_far(tower, far_model, 1000.0f); \
}

#define CREATE_GUN(number, x, z) { \
    alcatraz_guns[number] = vehicle_create(VEHICLE_TOWER_GUN, x, 312.0f, z, 0, 0, 0); \
    tower_gun_setup(alcatraz_guns[number], 6403, 6405, 6404, 6401, 6402, alcatraz_gun_map, alcatraz_gun_mesh); \
}

extern Vehicle *alcatraz_guns[GUNS];
extern Scenery *alcatraz_bodies[BODIES];

extern Vehicle *warship_setup();

const s32 alcatraz_body_count = BODIES;

const Place alcatraz_body_places[BODIES] = {
    { { -647.0f, 136.5f, -669.0f }, { -32768, -32768, 32768 } },
    { { -967.0f, 100.5f, -942.0f }, { 0, 27306, 0 } },
    { { -1100.0f, 100.5f, -700.0f }, { 0, -25387, 0 } },
    { { -997.0f, 100.5f, -888.0f }, { 0, -21131, 0 } },
    { { -870.0f, 100.5f, -801.0f }, { 0, -24115, 0 } },
    { { -827.0f, 100.5f, -699.0f }, { 0, -24928, 0 } },
    { { -1031.0f, 100.0f, -617.0f }, { 0, -32767, 0 } },
    { { -704.0f, 100.0f, -662.0f }, { 0, -32767, 0 } }
};

const s32 alcatraz_body_models[BODIES] = { 67, 61, 62, 63, 64, 65, 66, 66 };

const s32 alcatraz_block_count = BLOCKS;

const Place alcatraz_block_places[BLOCKS] = {
    { { -708.18463f, 104.0f, -579.5178f }, { 0, 26430, 0 } },
    { { -677.9587f, 104.0f, -578.00525f }, { 0, -32767, 0 } },
    { { -641.44403f, 104.0f, -602.39453f }, { 0, -27548, 0 } },
    { { -927.81635f, 104.0f, -857.9652f }, { 0, -27548, 0 } },
    { { -756.9814f, 104.0f, -788.3882f }, { 0, -32767, 0 } },
    { { -796.2132f, 104.0f, -941.5395f }, { 0, 26305, 0 } },
    { { -716.04724f, 104.0f, -775.3439f }, { 0, 30118, 0 } },
    { { -768.2034f, 104.0f, -782.48914f }, { 0, -32767, 0 } },
    { { -648.9861f, 104.0f, -807.53284f }, { 0, -27548, 0 } }
};

const s32 alcatraz_block_kinds[BLOCKS] = { 0, 1, 2, 2, 1, 0, 1, 1, 2 };

void alcatraz_ground_draw(Vehicle *vehicle)
{
    mat_push();
    mat_translate(0.0f, 0.0f, 0.0f);
    model_draw_address(NODES_ISLAND);
    model_draw_address(NODES_BACKGROUND);
    mat_pop();

    mat_push();
    mat_translate(0.0f, 0.0f, 0.0f);
    mat_scale(40.0f, 40.0f, 40.0f);
    model_draw_always(2739);
    mat_pop();
}

void alcatraz_destroy_gun(u32 number)
{
    if (number > GUNS - 1)
        return;
    alcatraz_guns[number]->health = 0;
}

void alcatraz_create_gun_towers(void)
{
    Vehicle *tower;

    CREATE_TOWER(-1027.0f, -1769.0f, NODES_LARGE_TOWER, NODES_LARGE_TOWER_FAR);
    CREATE_TOWER(14.0f, -1359.0f, NODES_SMALL_TOWER, NODES_SMALL_TOWER_FAR);
    CREATE_TOWER(-1008.0f, -2665.0f, NODES_LARGE_TOWER, NODES_LARGE_TOWER_FAR);
    CREATE_TOWER(-1777.0f, -1472.0f, NODES_SMALL_TOWER, NODES_SMALL_TOWER_FAR);
    scenery_vehicle_setup(vehicle_create(VEHICLE_SCENERY, -1027.0f, 20.0f, -1769.0f, 0, 0, 0),
        0, 0, NODES_BETWEEN_TOWERS, 0.0f, 0);

    CREATE_GUN(0, -1027.0f, -1769.0f);
    CREATE_GUN(1, -1008.0f, -2665.0f);
    CREATE_GUN(2, 14.0f, -1359.0f);
    CREATE_GUN(3, -1777.0f, -1472.0f);

    vehicle_create(VEHICLE_SEA, AT_CENTER);
    vehicle_create(VEHICLE_ISLAND_BUILDINGS, AT_CENTER);
}

void alcatraz_create_bodies(void)
{
    s32 i;

    for (i = 0; i < alcatraz_body_count; i++) {
        alcatraz_bodies[i] = scenery_create(alcatraz_body_models[i],
            &alcatraz_body_places[i].position, &alcatraz_body_places[i].rotation, -0.8f, 0);
        scenery_set_near(alcatraz_bodies[i], 20.0f);
    }
}

void alcatraz_remove_bodies(void)
{
    s32 i;

    for (i = 0; i < alcatraz_body_count; i++)
        job_delete(alcatraz_bodies[i]);
}

Vehicle *alcatraz_create_hovercraft(s32 (*can_leave)(void))
{
    Vehicle *vehicle = vehicle_create(VEHICLE_HOVERCRAFT, AT_CENTER);

    hovercraft_setup(vehicle, 5905, 5907, 5906, alcatraz_hovercraft_motion, can_leave);
    return vehicle;
}

static const Vec deck_positions[6] = {
    { 92.5139f, 43.5f, -43.9943f },
    { 27.4055f, 40.5f, 49.3969f },
    { 38.2024f, 88.2f, 21.5281f },
    { 178.1206f, 46.3f, 33.8816f },
    { 71.6768f, 42.2f, 32.5956f },
    { 133.6354f, 55.5f, 0.7831f }
};

static const Angles16 deck_rotations[6] = {
    { 0, 18595, 0 },
    { 0, -25096, 0 },
    { 0, 7323, 0 },
    { 0, 30989, 0 },
    { 0, -8081, 0 },
    { 0, -72, 0 }
};

#define BODY_ON_DECK(model, number) model, &deck_positions[number], &deck_rotations[number]
#define NO_BODY 0, 0, 0

#define CREATE_WARSHIP(number, first_body, second_body, motion) \
    warship_setup(vehicle_create(VEHICLE_WARSHIP, AT_CENTER), \
        MODEL_WARSHIP, MODEL_WARSHIP_NUMBER + number, MODEL_WARSHIP_FAR, \
        first_body, second_body, motion, 0, 0, 0, can_move)

void alcatraz_create_warships(s32 (*can_move)(void))
{
    CREATE_WARSHIP(0, BODY_ON_DECK(63, 2), BODY_ON_DECK(64, 3), alcatraz_warship_motion_0);
    CREATE_WARSHIP(1, NO_BODY, NO_BODY, alcatraz_warship_motion_1);
    CREATE_WARSHIP(2, NO_BODY, NO_BODY, alcatraz_warship_motion_2);
    CREATE_WARSHIP(3, BODY_ON_DECK(61, 0), BODY_ON_DECK(62, 1), alcatraz_warship_motion_3);
    CREATE_WARSHIP(4, NO_BODY, NO_BODY, alcatraz_warship_motion_4);
    CREATE_WARSHIP(5, NO_BODY, NO_BODY, alcatraz_warship_motion_5);
    CREATE_WARSHIP(6, BODY_ON_DECK(66, 4), BODY_ON_DECK(67, 5), alcatraz_warship_motion_6);
}

const s32 alcatraz_block_shapes[BLOCK_KINDS] = { 0x940818, 0x9408DF, 0x9409A9 };
const s32 alcatraz_block_radii[BLOCK_KINDS] = { 0x1010, 0x1012, 0x1154 };
const Polygon *const alcatraz_block_polygons[BLOCK_KINDS] = { alcatraz_cube, alcatraz_cube, alcatraz_cube };
const s32 alcatraz_block_sizes[BLOCK_KINDS] = { 184, 184, 184 };

char *alcatraz_briefing =
    "$2DATE:08 AUGUST 2025\nTIME OVER TARGET: 07:30HOURS\n\nOPERATION TIME LIMIT 000SEC$6";

void alcatraz_scenery_stop(Vehicle *ground)
{
}

void alcatraz_show_briefing(void)
{
    if (game_state == GAME_PLAY) {
        alcatraz_briefing[73] = time_limit / 6000 + '0';
        alcatraz_briefing[74] = time_limit / 600 % 10 + '0';
        alcatraz_briefing[75] = time_limit / 60 % 10 + '0';
        stage_title_job_create(3, 15, 1);
        fade_from_black_start(2, 0.7f);
        text_job_create(14, 26, alcatraz_briefing, 1)->wait = 30;
    }
}
