#include "translate.h"
#include "vehicle.h"
#include "game.h"
#include "ground.h"
#include "stage.h"
#include "rom/collision.h"
#include "rom/culling.h"
#include "rom/other.h"

/* The health of a vehicle that nobody can destroy. */
#define ENDLESS 32767

/* Some start functions return the vehicle, and vehicle_create does not use the result. */
#define START(function) ((void (*)(Vehicle *))function)

#define NO_SHAPE 0, 0, 0, 0

const VehicleKind vehicle_kinds[] = {
    { BANK_COLLISION, NO_SHAPE, 0, demo_floor_draw, 0, 0, MOVEMENT_NONE, ENDLESS },
    { BANK_COLLISION, SHAPE(test_ground), 0, test_ground_draw, 0, 0, MOVEMENT_NONE, ENDLESS },
    { BANK_CULLING, SHAPE(yosemite_ride_ground), 0, 0, 0, 0, MOVEMENT_NONE, ENDLESS },
    { BANK_COLLISION, SHAPE(yosemite_ground), 0, 0, 0, 0, MOVEMENT_NONE, ENDLESS },
    { BANK_COLLISION, SHAPE(la_ground), 0, la_ground_draw, 0, la_ground_stop, MOVEMENT_NONE, ENDLESS },
    { BANK_COLLISION, NO_SHAPE, 0, los_angeles_scene_draw, 0, 0, MOVEMENT_NONE, ENDLESS },
    { BANK_COLLISION, NO_SHAPE, breakable_update, breakable_draw, breakable_start, breakable_stop, MOVEMENT_PLACED,
      1 },
    { BANK_COLLISION, NO_SHAPE, moving_vehicle_update, moving_vehicle_draw, moving_vehicle_start,
      moving_vehicle_stop, MOVEMENT_FREE, 512 },
    { BANK_COLLISION, NO_SHAPE, train_turret_update, train_turret_draw, START(train_turret_start), train_turret_stop,
      MOVEMENT_FREE, 30 },
    { BANK_COLLISION, NO_SHAPE, train_gun_update, train_gun_draw, START(train_gun_start), train_gun_stop,
      MOVEMENT_FREE, 10 },
    { BANK_COLLISION, SHAPE(yosemite_tower), yosemite_tower_update, yosemite_tower_draw, START(yosemite_tower_start),
      yosemite_tower_stop, MOVEMENT_POSITION, ENDLESS },
    { BANK_COLLISION, NO_SHAPE, breakable_update, breakable_draw, breakable_start, breakable_stop, MOVEMENT_PLACED,
      4 },
    { BANK_COLLISION, NO_SHAPE, hatch_update, hatch_draw, START(hatch_start), hatch_stop, MOVEMENT_FREE, 512 },
    { BANK_COLLISION, NO_SHAPE, 0, yosemite_zones_draw, 0, 0, MOVEMENT_NONE, ENDLESS },
    { BANK_OTHER_DATA, SHAPE(vegas_ground), 0, vegas_ground_draw, 0, 0, MOVEMENT_NONE, ENDLESS },
    { BANK_COLLISION, NO_SHAPE, mirror_update, mirror_draw, mirror_start, mirror_stop, MOVEMENT_NONE, ENDLESS },
    { BANK_COLLISION, NO_SHAPE, car_update, car_draw, 0, 0, MOVEMENT_FREE, 2 },
    { BANK_COLLISION, NO_SHAPE, glass_window_update, glass_window_draw, glass_window_start, glass_window_stop,
      MOVEMENT_PLACED, 1 },
    { BANK_COLLISION, NO_SHAPE, helicopter_update, helicopter_draw, 0, 0, MOVEMENT_FREE, 25 },
    { BANK_COLLISION, NO_SHAPE, still_model_update, still_model_draw, 0, 0, MOVEMENT_NONE, 512 },
    { BANK_COLLISION, SHAPE(yosemite_second_ground), 0, 0, 0, 0, MOVEMENT_NONE, ENDLESS },
    { BANK_COLLISION, NO_SHAPE, parked_car_update, parked_car_draw, 0, 0, MOVEMENT_FREE, 2 },
    { BANK_COLLISION, NO_SHAPE, 0, scenery_vehicle_draw, START(scenery_vehicle_start), scenery_vehicle_stop,
      MOVEMENT_PLACED, 2 },
    { BANK_COLLISION, SHAPE(tank_body), tank_update, tank_draw, tank_start, tank_stop, MOVEMENT_FREE, 40 },
    { BANK_COLLISION, SHAPE(tank_turret), tank_turret_update, tank_turret_draw, tank_turret_start, tank_turret_stop,
      MOVEMENT_FREE, 40 },
    { BANK_COLLISION, NO_SHAPE, tank_gun_update, tank_gun_draw, tank_gun_start, tank_gun_stop, MOVEMENT_FREE, 40 },
    { BANK_COLLISION, NO_SHAPE, street_car_update, street_car_draw, 0, 0, MOVEMENT_PLACED, 1 },
    { BANK_COLLISION, NO_SHAPE, glass_pane_update, glass_pane_draw, 0, glass_pane_stop, MOVEMENT_PLACED, 1 },
    { BANK_OTHER_DATA, SHAPE(alcatraz_ground), 0, alcatraz_ground_draw, 0, 0, MOVEMENT_FREE, ENDLESS },
    { BANK_COLLISION, SHAPE(aircraft_hatch), aircraft_update, aircraft_draw, START(aircraft_start), 0, MOVEMENT_FREE,
      ENDLESS },
    { BANK_CULLING, SHAPE(aircraft_hull), 0, aircraft_hull_draw, 0, 0, MOVEMENT_NONE, ENDLESS },
    { BANK_COLLISION, SHAPE(aircraft_core), 0, aircraft_core_check, 0, 0, MOVEMENT_POSITION, 400 },
    { BANK_CULLING, SHAPE(warship_hull), warship_update, warship_draw, 0, 0, MOVEMENT_FREE, 1000 },
    { BANK_COLLISION, SHAPE(alcatraz_second_ground), 0, 0, 0, 0, MOVEMENT_NONE, ENDLESS },
    { BANK_COLLISION, NO_SHAPE, tower_gun_update, tower_gun_draw, 0, 0, MOVEMENT_FREE, 24 },
    { BANK_CULLING, SHAPE(alcatraz_sea), 0, 0, 0, 0, MOVEMENT_NONE, ENDLESS },
    { BANK_CULLING, SHAPE(hovercraft_hull), hovercraft_update, hovercraft_draw, 0, 0, MOVEMENT_FREE, 10000 },
    { BANK_COLLISION, NO_SHAPE, truck_update, truck_draw, 0, 0, MOVEMENT_FREE, 30 },
};
