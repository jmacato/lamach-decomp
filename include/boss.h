#ifndef BOSS_H
#define BOSS_H

#include "actor.h"
#include "mesh.h"
#include "vehicle.h"

typedef struct Boss Boss;

/* The boss of Yosemite is made of five bosses: the machine is the parent of its arms and launchers.
   The aircraft is the boss of Los Angeles, the walkers are the bosses of Las Vegas. */
typedef enum {
    BOSS_YOSEMITE,
    BOSS_YOSEMITE_RIGHT_ARM,
    BOSS_YOSEMITE_LEFT_ARM,
    BOSS_YOSEMITE_RIGHT_LAUNCHER,
    BOSS_YOSEMITE_LEFT_LAUNCHER,
    BOSS_AIRCRAFT,
    BOSS_AIRCRAFT_RIGHT_ENGINE,
    BOSS_AIRCRAFT_LEFT_ENGINE,
    BOSS_DRONE,
    BOSS_VEHICLE,
    BOSS_WALKER,
    BOSS_YOSEMITE_MISSILE
} BossType;

/* What boss_update does with a boss. Each type starts in its own mode. */
typedef enum {
    BOSS_MODE_LOOP,
    BOSS_MODE_YOSEMITE = 2,
    BOSS_MODE_YOSEMITE_RIGHT_ARM,
    BOSS_MODE_YOSEMITE_LEFT_ARM,
    BOSS_MODE_YOSEMITE_RIGHT_LAUNCHER,
    BOSS_MODE_YOSEMITE_LEFT_LAUNCHER,
    BOSS_MODE_AIRCRAFT,
    BOSS_MODE_AIRCRAFT_RIGHT_ENGINE,
    BOSS_MODE_AIRCRAFT_LEFT_ENGINE,
    BOSS_MODE_DRONE,
    BOSS_MODE_VEHICLE,
    BOSS_MODE_WALKER_LEADER,
    BOSS_MODE_WALKER_STAND,
    BOSS_MODE_WALKER_READY,
    BOSS_MODE_WALKER_FOLLOWER,
    BOSS_MODE_WALKER_DEAD,
    BOSS_MODE_WALKER_FALL,
    BOSS_MODE_YOSEMITE_MISSILE
} BossMode;

/* Boss.flags */
#define BOSS_PAUSED 1
#define BOSS_REMOVE 2

/* Boss.state */
#define BOSS_NO_HIT 2
#define BOSS_FADING 4
#define BOSS_DEAD 16

/* BossPart.flags: a part that turns to the player, or whose angle does not come from the motion */
#define BOSS_PART_AIM_X 1
#define BOSS_PART_AIM_Y 2
#define BOSS_PART_AIM_Z 4
#define BOSS_PART_FREE_X 8
#define BOSS_PART_FREE_Y 16
#define BOSS_PART_FREE_Z 32

/* BossPart.stage, also the index of BossKind.models */
enum { BOSS_PART_NEW, BOSS_PART_DAMAGED, BOSS_PART_BROKEN };

/* Commands that a boss accepts */
enum {
    BOSS_COMMAND_DELETE = 1,
    BOSS_COMMAND_PAUSE = 2,
    BOSS_COMMAND_RESUME = 3,
    BOSS_COMMAND_PARENT = 4,
    BOSS_COMMAND_GOAL = 19,
    BOSS_COMMAND_MODE = 20,
    BOSS_COMMAND_POSITION = 22,
    BOSS_COMMAND_VELOCITY = 23,
    BOSS_COMMAND_CAMERA_RANK = 33
};

typedef struct {
    const ShapeMap *map;
    const MeshFace *mesh;
    s32 map_size;
    s32 mesh_size;
} Look;

typedef struct {
    Boss *owner;
    Vec position;
    Angles rotation;
    Angles twist;
    s32 model;
    u16 flags;
    u16 index;
    s16 factor;
    Matrix matrix;
    Matrix frame;
    Matrix inverse;
    f32 radius;
    Look collision;
    Vec place;
    s16 life;
    s16 last_life;
    s16 stage;
    u16 flash;
    u16 state;
} BossPart;

struct Boss {
    FIGHTER(Boss)
    u16 spare1;
    s16 target_rank;
    s16 parts_left;
    s16 player;
    Matrix pose;
    Vec middle;
    Vec center;
    f32 radius;
    f32 margin;
    s32 score;
    u32 part_count;
    const s32 *models[4];
    u16 mode;
    s16 step;
    s16 timer;
    s16 work;
    s16 counter;
    s16 place;
    f32 advance;
    f32 base_height;
    Vec focus;
    Vec stop_point;
    s16 attack_time;
    u16 formation;
    s16 phase;
    u16 spare2;
    Vec delta;
    Vec goal;
    Vec spare3;
    u16 spare4[16][2];
    u16 spare5[4];
    f32 spare6[4];
    Vec spare7[4];
    s32 motion;
    const f32 *keys;
    u8 spare8[4];
    s16 frame;
    s16 frames;
    u16 hit_toggle;
    s16 side;
    u32 hits;
    u32 hits_high;
    Vec eye;
    Vec old_player_velocity;
    BossPart parts[64];
};

/* For each part, one key for each frame: the position x, y, z and the rotation x, y, z in radians. */
typedef struct {
    const f32 *keys;
    s32 length;
} BossMotion;

typedef struct {
    void (*draw)();
    const s32 *models[4];
    u16 life[64];
    u16 flags[64];
    u16 factors[64];
    const BossMotion *motions;
    u16 count;
    const Look *collisions;
    u16 start_mode;
    u16 full_life;
    s32 score;
} BossKind;

extern Boss *boss_list;
extern const BossKind boss_kinds[];

extern const s32 boss_kind_count;
extern const s32 boss_aircraft_models[];
extern const s32 boss_aircraft_broken_models[];
extern const Look boss_aircraft_collision[];
extern const s32 boss_aircraft_right_engine_models[];
extern const s32 boss_aircraft_right_engine_broken_models[];
extern const Look boss_aircraft_right_engine_collision[];
extern const s32 boss_aircraft_left_engine_models[];
extern const s32 boss_aircraft_left_engine_broken_models[];
extern const Look boss_aircraft_left_engine_collision[];
extern const s32 boss_drone_models[];
extern const Look boss_drone_collision[];
extern const s32 boss_walker_models[];
extern const s32 boss_walker_broken_models[];
extern const Look boss_walker_collision[];
extern const s32 boss_yosemite_models[];
extern const Look boss_yosemite_collision[];
extern const s32 boss_yosemite_right_arm_models[];
extern const Look boss_yosemite_right_arm_collision[];
extern const s32 boss_yosemite_left_arm_models[];
extern const Look boss_yosemite_left_arm_collision[];
extern const s32 boss_yosemite_right_launcher_models[];
extern const Look boss_yosemite_right_launcher_collision[];
extern const s32 boss_yosemite_left_launcher_models[];
extern const Look boss_yosemite_left_launcher_collision[];
extern const s32 boss_yosemite_missile_models[];
extern const Look boss_yosemite_missile_collision[];
extern const BossMotion boss_yosemite_motions[];
extern const BossMotion boss_yosemite_right_arm_motions[];
extern const BossMotion boss_yosemite_left_arm_motions[];
extern const BossMotion boss_yosemite_launcher_1_motions[];
extern const BossMotion boss_yosemite_launcher_2_motions[];
extern const BossMotion boss_yosemite_missile_motions[];
extern const BossMotion boss_aircraft_motions[];
extern const BossMotion boss_aircraft_right_engine_motions[];
extern const BossMotion boss_aircraft_left_engine_motions[];
extern const BossMotion boss_drone_motions[];
extern const BossMotion boss_vegas_motions[];

extern void boss_list_init(void);
extern Boss *boss_find(s32 id);
extern s32 boss_count();
extern void boss_motion_start();
extern void boss_motion_step();
extern void boss_part_damage();
extern void boss_defeat();
extern Boss *boss_create(f32 x, f32 y, f32 z, s32 rx, s32 ry, s32 rz, Vehicle *parent, s32 type);
extern s32 boss_create_id(f32 x, f32 y, f32 z, s32 rx, s32 ry, s32 rz, Vehicle *parent, s32 type);

extern void boss_gauge_reset(void);
extern void boss_gauge_start();
extern void boss_gauge_reset_wait();
extern void boss_gauge_draw();
extern void boss_targets_draw(Boss *boss);
extern void boss_yosemite_draw(Boss *boss);
extern void boss_aircraft_draw(Boss *boss);
extern void boss_walker_draw(Boss *boss);
extern void boss_update(Boss *boss);

extern void boss_chain_test_start(void);
#endif
