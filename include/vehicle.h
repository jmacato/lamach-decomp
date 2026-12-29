#ifndef VEHICLE_H
#define VEHICLE_H

#include "actor.h"
#include "mesh.h"
#include "model.h"
#include "path.h"
#include "zone.h"

typedef struct Vehicle Vehicle;

struct Vehicle {
    ACTOR(Vehicle, (Vehicle *))
    void (*start)(Vehicle *);
    void (*stop)(Vehicle *);
    s16 player;
    u16 hidden;
    s16 health;
    s16 rider;
    u16 sway;
    s16 spare1;
    u16 movement;
    u8 spare2[6];
    const ShapeMap *map;
    const MeshFace *mesh;
    Matrix matrix;
    Matrix inverse;
    Matrix spin_matrix;
    Matrix spin_inverse;
    Vehicle *next;
    f32 radius;
};

typedef struct {
    s32 bank;
    const ShapeMap *map;
    const MeshFace *mesh;
    s32 map_size;
    s32 mesh_size;
    void (*update)(Vehicle *);
    void (*draw)(Vehicle *);
    void (*start)(Vehicle *);
    void (*stop)(Vehicle *);
    u16 movement;
    u16 health;
} VehicleKind;

/* Bits of flags. A hidden object is not drawn, and no bullet or wall test finds it. */
enum { VEHICLE_HIDDEN = 1, VEHICLE_DELETE = 2 };

/* The types for breakable_init. The game does not delete an object with KEEP after its pieces are gone. */
enum { BREAKABLE_EXPLODE, BREAKABLE_BREAK, BREAKABLE_BREAK_KEEP, BREAKABLE_EXPLODE_KEEP };

/* Movement of a kind: how the wall tests follow the object. */
enum { MOVEMENT_NONE, MOVEMENT_POSITION, MOVEMENT_PLACED, MOVEMENT_FREE };

/* Index of vehicle_kinds. */
typedef enum {
    VEHICLE_DEMO_FLOOR,
    VEHICLE_TEST_GROUND,
    VEHICLE_YOSEMITE_RIDE,
    VEHICLE_YOSEMITE_DEPOT,
    VEHICLE_LA_GROUND,
    VEHICLE_LA_SCENERY,
    VEHICLE_BREAKABLE,
    VEHICLE_TRAIN_CAR,
    VEHICLE_TRAIN_TURRET,
    VEHICLE_TRAIN_GUN,
    VEHICLE_YOSEMITE_TOWER,
    VEHICLE_EXPLOSIVE,
    VEHICLE_HATCH,
    VEHICLE_YOSEMITE_ZONES,
    VEHICLE_VEGAS_GROUND,
    VEHICLE_MIRROR,
    VEHICLE_CAR,
    VEHICLE_WINDOW,
    VEHICLE_HELICOPTER,
    VEHICLE_STILL_MODEL,
    VEHICLE_YOSEMITE_RAILWAY,
    VEHICLE_PARKED_CAR,
    VEHICLE_SCENERY,
    VEHICLE_TANK,
    VEHICLE_TANK_TURRET,
    VEHICLE_TANK_GUN,
    VEHICLE_STREET_CAR,
    VEHICLE_PANE,
    VEHICLE_ALCATRAZ_GROUND,
    VEHICLE_AIRCRAFT,
    VEHICLE_AIRCRAFT_HULL,
    VEHICLE_AIRCRAFT_CORE,
    VEHICLE_WARSHIP,
    VEHICLE_ISLAND_BUILDINGS,
    VEHICLE_TOWER_GUN,
    VEHICLE_SEA,
    VEHICLE_HOVERCRAFT,
    VEHICLE_TRUCK
} VehicleType;

/* The sounds of a vehicle that passes by: it comes, and it goes. */
enum { ENGINE_ON = 1, ENGINE_OFF = 2 };

enum { CAR_ON_ROAD, CAR_FLYING, CAR_GONE };

#define VEHICLE_GRAVITY -98.1

/* The strength of the blast that throws a car. It is one half at the distance 500. */
#define BLAST_POWER(distance) (((1.0f - (distance) / 500.0f) * 0.5f) + 0.5f)

#define VEHICLE_ENTER(vehicle) \
    mat_push(); \
    TRANSLATE((vehicle)->position); \
    MAT_TURN((vehicle)->rotation)

#define CAR_DRAW_WHEELS(car) \
    mat_push(); \
    TRANSLATE((car)->rear_place); \
    mat_turn_z((car)->turn); \
    model_draw((car)->rear_wheel); \
    mat_pop(); \
    TRANSLATE((car)->front_place); \
    mat_turn_z((car)->turn); \
    model_draw((car)->front_wheel)

#define CAR_SET_SPIN(car, vehicle, way, speed) \
    do { \
        mat_push_unit(); \
        MAT_TURN_BACK((vehicle)->rotation); \
        mat_apply(way, &way); \
        (car)->spin.x = (speed).x * way.y; \
        (car)->spin.y = (speed).y * way.x; \
        (car)->spin.z = (speed).z * way.z; \
        mat_pop(); \
    } while (0)

extern const VehicleKind vehicle_kinds[];

/* The position and the rotation for vehicle_create, from a Place. */
#define AT_PLACE(place) (place)->position.x, (place)->position.y, (place)->position.z, \
    (place)->rotation.x, (place)->rotation.y, (place)->rotation.z

/* The place of an object that breaks. No function reads health and link. */
typedef struct {
    u16 kind;
    u16 health;
    Vec position;
    Angles16 rotation;
    s16 link;
    s32 shape;
    const Polygon *polygons;
    s32 model_radius;
    s32 size;
    s32 spare;
    const ShapeMap *map;
    const MeshFace *mesh;
} ObjectPlace;

/* The models of a car. */
typedef struct {
    s32 body;
    s32 middle;
    s32 far;
    s32 front_wheel;
    s32 rear_wheel;
    s32 glass;
    u32 kind;
    s32 unbreakable;
} CarModels;

extern Vehicle *vehicle_list;
extern Vehicle *vehicle_visible_list;

extern void vehicle_list_init(void);
extern Vehicle *vehicle_find(s32 id);
extern s32 vehicle_place_get();
extern void vehicle_visible_collect(void);
extern Vehicle *vehicle_create(s32 kind, f32 x, f32 y, f32 z, s32 angle_x, s32 angle_y, s32 angle_z);
extern void zone_draw(const Zone *zone, Vec *position);

extern void vehicle_mark_removed();

extern void breakable_update(Vehicle *vehicle);
extern void breakable_draw(Vehicle *vehicle);
extern void breakable_start(Vehicle *vehicle);
extern void breakable_stop(Vehicle *vehicle);
extern Vehicle *breakable_init(Vehicle *vehicle, s32 shape, const Polygon *polygons, s32 model_radius, s32 size,
    s32 type, const ShapeMap *map, const MeshFace *faces);
extern void glass_window_update(Vehicle *vehicle);
extern void glass_window_draw(Vehicle *vehicle);
extern void glass_window_start(Vehicle *vehicle);
extern void glass_window_stop(Vehicle *vehicle);
extern void glass_pane_update(Vehicle *vehicle);
extern void glass_pane_draw(Vehicle *vehicle);
extern void glass_pane_stop(Vehicle *vehicle);
extern Vehicle *glass_pane_init(Vehicle *vehicle, s32 shape, const Polygon *polygons, s32 size,
    const ShapeMap *vehicle_map, const MeshFace *vehicle_mesh, const ShapeMap *map, const MeshFace *faces);
extern Vehicle *yosemite_tower_start(Vehicle *vehicle);
extern void yosemite_tower_stop(Vehicle *vehicle);
extern void yosemite_tower_update(Vehicle *vehicle);
extern void yosemite_tower_draw(Vehicle *vehicle);
extern Vehicle *yosemite_tower_set_parts(Vehicle *vehicle, const ObjectPlace *places, s32 (*ready)(void),
    const ShapeMap *vehicle_map, const MeshFace *vehicle_mesh, const ShapeMap *map, const MeshFace *faces);
extern void mirror_update(Vehicle *vehicle);
extern void mirror_draw(Vehicle *vehicle);
extern void mirror_start(Vehicle *vehicle);
extern void mirror_stop(Vehicle *vehicle);
extern Vehicle *mirror_init(Vehicle *vehicle, const Polygon *polygons, s32 model_radius, s32 size, f32 cosine,
    s32 (*ready)(void));

extern Vehicle **breakable_list_create(const ObjectPlace *places, Vehicle *parent, const ShapeMap *map,
    const MeshFace *faces, s32 *count);

extern void moving_vehicle_update(Vehicle *vehicle);
extern void moving_vehicle_draw(Vehicle *vehicle);
extern void moving_vehicle_start(Vehicle *vehicle);
extern void moving_vehicle_stop(Vehicle *vehicle);
extern Vehicle *moving_vehicle_init(Vehicle *vehicle, const MotionData *motion, s32 model, const ShapeMap *map,
    const MeshFace *mesh, const ShapeMap *ground, const MeshFace *faces, f32 time, f32 speed, s32 mode);
extern void moving_vehicle_set_view(Vehicle *vehicle, f32 cosine);

typedef struct Scenery Scenery;

extern Scenery *scenery_create(s32 model, const Vec *position, const Angles *rotation, f32 view_limit,
    s32 (*visible)(void));
extern void scenery_set_near(Scenery *scenery, f32 distance);
extern void scenery_vehicle_draw(Vehicle *scenery);
extern Vehicle *scenery_vehicle_start(Vehicle *scenery);
extern void scenery_vehicle_stop(Vehicle *scenery);
extern Vehicle *scenery_vehicle_setup(Vehicle *scenery, Vehicle *parent, s32 model, s32 chip_address, f32 view_limit,
    s32 (*visible)(void));
extern void scenery_vehicle_set_far(Vehicle *scenery, s32 far, f32 distance);
extern void billboard_create(s32 model, const Vec *position, f32 view_limit);

extern void train_turret_update(Vehicle *vehicle);
extern void train_turret_draw(Vehicle *vehicle);
extern Vehicle *train_turret_start(Vehicle *vehicle);
extern void train_turret_stop(Vehicle *vehicle);
extern void train_turret_init(Vehicle *vehicle, Vehicle *base, s32 model, const ShapeMap *map, const MeshFace *mesh,
    s32 (*hidden)(void));
extern void train_gun_update(Vehicle *vehicle);
extern void train_gun_draw(Vehicle *vehicle);
extern Vehicle *train_gun_start(Vehicle *vehicle);
extern void train_gun_stop(Vehicle *vehicle);
extern void train_gun_init(Vehicle *vehicle, Vehicle *base, s32 model, s32 barrel, const ShapeMap *map,
    const MeshFace *mesh, s32 (*hidden)(void));
extern void hatch_update(Vehicle *vehicle);
extern void hatch_draw(Vehicle *vehicle);
extern Vehicle *hatch_start(Vehicle *vehicle);
extern void hatch_stop(Vehicle *vehicle);
extern void hatch_init();

extern void car_update(Vehicle *vehicle);
extern void car_draw(Vehicle *vehicle);
extern Vehicle *car_setup(Vehicle *vehicle, const MotionData *motion, f32 time, const CarModels *models,
    const Vec *front_place, const Vec *rear_place, const ShapeMap *map, const MeshFace *mesh);
extern void parked_car_update(Vehicle *vehicle);
extern void parked_car_draw(Vehicle *vehicle);
extern Vehicle *parked_car_setup(Vehicle *vehicle, const MotionData *motion, f32 time, const CarModels *models,
    const Vec *front_place, const Vec *rear_place, const ShapeMap *map, const MeshFace *mesh);
extern void parked_car_set_whole(Vehicle *vehicle, s32 whole);
extern void helicopter_update(Vehicle *vehicle);
extern void helicopter_draw(Vehicle *vehicle);
extern Vehicle *helicopter_setup(Vehicle *vehicle, const MotionData *motion, f32 time, f32 speed, s32 body, s32 rotor,
    s32 tail, const ShapeMap *map, const MeshFace *mesh, const ShapeMap *second_map,
    const MeshFace *second_mesh, const ShapeMap *third_map, const MeshFace *third_mesh);
extern void helicopter_set_end_check(Vehicle *vehicle, s32 (*can_leave)(void));
extern void helicopter_set_wreck(Vehicle *vehicle, s32 wreck, const ShapeMap *map, const MeshFace *mesh);
extern void still_model_update(Vehicle *vehicle);
extern void still_model_draw(Vehicle *vehicle);
extern void truck_update(Vehicle *vehicle);
extern void truck_draw(Vehicle *vehicle);
extern Vehicle *truck_setup(Vehicle *vehicle, s32 body, s32 wreck, s32 wheels, const ShapeMap *map,
    const MeshFace *mesh);

extern void tank_gun_update(Vehicle *vehicle);
extern void tank_gun_draw(Vehicle *vehicle);
extern void tank_gun_start(Vehicle *vehicle);
extern void tank_gun_stop(Vehicle *vehicle);
extern void tank_turret_update(Vehicle *vehicle);
extern void tank_turret_draw(Vehicle *vehicle);
extern void tank_turret_start(Vehicle *vehicle);
extern void tank_turret_stop(Vehicle *vehicle);
extern void tank_turret_setup();
extern void tank_update(Vehicle *vehicle);
extern void tank_draw(Vehicle *vehicle);
extern void tank_start(Vehicle *vehicle);
extern void tank_stop(Vehicle *vehicle);
extern void street_car_update(Vehicle *vehicle);
extern void street_car_draw(Vehicle *vehicle);
extern Vehicle *street_car_setup();

extern void water_far_create();
extern void water_near_create();

extern void warship_update(Vehicle *vehicle);
extern void warship_draw(Vehicle *vehicle);
extern void tower_gun_update(Vehicle *vehicle);
extern void tower_gun_draw(Vehicle *vehicle);
extern Vehicle *tower_gun_setup();
extern void hovercraft_update(Vehicle *vehicle);
extern void hovercraft_draw(Vehicle *vehicle);
extern Vehicle *hovercraft_setup();

extern void aircraft_propellers_draw(void);
extern void aircraft_hull_draw(Vehicle *vehicle);
extern void aircraft_mission_show(void);

extern void aircraft_hatch_set();
extern void aircraft_draw(Vehicle *vehicle);
extern void aircraft_update(Vehicle *vehicle);
extern Vehicle *aircraft_start(Vehicle *vehicle);
extern void aircraft_core_check(Vehicle *core);
extern void aircraft_crew_mood_update(void);
#endif
