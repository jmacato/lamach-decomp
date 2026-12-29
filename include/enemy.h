#ifndef ENEMY_H
#define ENEMY_H
/* Types of the enemy object and its tables. */

#include "actor.h"
#include "vehicle.h"

typedef struct Enemy Enemy;

typedef struct Part {
    Enemy *owner;
    s32 models[4];
    u16 type;
    u16 mask;
    s16 weapon;
    s16 held;
    s32 weapon_model;
    Vec weapon_place;
    Vec muzzle;
    Matrix matrix;
    Vec angle;
    Vec spin;
    Vec twist;
    Vec force;
    Vec torque;
    struct Part *parent;
    struct Part *child;
    struct Part *next;
    Vec pos;
    Vec speed;
    s16 health;
    s16 state;
    s16 mode;
    s16 timer;
    f32 mass;
    Vec total_force;
    Vec total_torque;
    Vec joint_force;
    Vec joint_torque;
    Vec inertia;
    Vec inverse;
} Part;

/* The values of type in Part. PART_RIGHT_HAND has the weapon. */
enum {
    PART_WAIST,
    PART_CHEST,
    PART_NECK,
    PART_HEAD,
    PART_RIGHT_ARM,
    PART_RIGHT_FOREARM,
    PART_RIGHT_HAND,
    PART_LEFT_ARM,
    PART_LEFT_FOREARM,
    PART_LEFT_HAND,
    PART_RIGHT_THIGH,
    PART_RIGHT_SHIN,
    PART_RIGHT_FOOT,
    PART_LEFT_THIGH,
    PART_LEFT_SHIN,
    PART_LEFT_FOOT,
    PART_COUNT
};

/* The values of state in Part. */
enum {
    PART_WHOLE,
    PART_DAMAGED,
    PART_DESTROYED
};

/* The values of mode in Part. */
enum {
    PART_STEADY,
    PART_BREAKING,
    PART_BURSTING
};

typedef enum {
    AI_NOMOVE,
    AI_WAIT,
    AI_MOVE,
    AI_ATTACK,
    AI_NIGE,
    AI_FALL,
    AI_YARARE,
    AI_DEAD,
    AI_LOOKFORWEAPON,
    AI_YOKE
} Ai;

struct Enemy {
    FIGHTER(Enemy)
    s16 detail;
    s16 target_rank;
    s16 parts_left;
    s16 ground;
    f32 altitude;
    Matrix shadow_matrix;
    Matrix head_matrix;
    s32 last_player;
    s32 score;
    s32 part_score;
    u16 combo;
    u16 combo_step;
    f32 wing_angle;
    f32 last_flame;
    s16 flame_time;
    u16 modes[3];
    u16 now_mode;
    s16 ai_count;
    s16 ai_count2;
    s16 ai_count3;
    s16 aim_time;
    f32 jump_speed;
    f32 spare1;
    Vec goal_offset;
    Vec jump_velocity;
    s16 attack_style;
    s16 weapon;
    s16 angry;
    s16 fear;
    u16 ai_state;
    s16 shots;
    s16 burst;
    s16 grounded;
    Vec home;
    Vec ground_velocity;
    Vec ai_vector;
    Vec goal;
    u16 leader;
    s16 spare_order;
    s16 spare2;
    s16 push_time;
    Vec push;
    s16 extra_damage;
    s16 spare3;
    s16 spare4;
    s16 spare5;
    Vec center;
    Vec body_offset;
    Vec body_offset_step;
    f32 motion_stretch;
    f32 extra_stretch;
    s16 stiff_time;
    u16 hit_motions;
    s16 motion;
    s16 frame;
    s16 end_pose;
    s16 hit_count;
    s16 length;
    s16 time;
    s16 hit_time;
    f32 frame_time;
    Vec aim;
    Vec aim_velocity;
    Part parts[16];
    Vec right_knee;
    Vec left_knee;
};

typedef struct {
    u16 body;
    u16 flags;
    void (*draw)();
    s32 shadow;
    const s32 *part_models[4][4];
    u16 mode;
    u16 life;
    u16 health[16];
    s16 weapons[16];
    s16 hit_motions;
    f32 height;
    f32 aim_stretch;
    f32 weight;
    s16 slip;
    s16 drag;
    u16 sound;
    u16 range;
    f32 hit_weight;
    s32 flinch_time;
} Kind;

typedef struct {
    f32 radius;
    Vec place;
    Vec offset;
    f32 mass;
    f32 inertia[3];
    f32 range[3][2];
    f32 stiffness;
    f32 factor;
} Joint;

typedef struct {
    s32 model;
    u16 weapon;
    s16 priority;
    Vec place;
    Vec offset;
    u16 shots;
} WeaponModel;

typedef struct {
    u32 time;
    Vec position;
    Vec angles[16];
} Frame;

/* The two parts of Frame.time. */
#define FRAME_LAST 0x8000
#define FRAME_TIME 0x7FFF

typedef struct {
    s32 flags;
    u32 time;
    f32 stretch;
    const Frame *frames;
} Motion;

/* The values of type in Enemy: the rows of enemy_kinds. The PERSON_ values are civilians. */
enum {
    ENEMY_SOLDIER = 1,
    ENEMY_BROKEN_SOLDIER = 6,
    ENEMY_BIKE_RIDER = 9,
    ENEMY_JET_PACK = 11,
    ENEMY_TRAIN_SOLDIER = 12,
    ENEMY_FOOT_JETS = 13,
    ENEMY_BOSS_RIDER = 16,
    PERSON_TARGET_FLYER = 17,
    PERSON_MARKED_FLYER = 18,
    ENEMY_BIG_BIKE_RIDER = 19,
    ENEMY_BIG_BIKE_GUNNER = 20,
    ENEMY_BROKEN_TRAIN_SOLDIER = 21,
    PERSON_1 = 22,
    PERSON_2 = 23,
    PERSON_3 = 24,
    PERSON_4 = 25,
    PERSON_5 = 26,
    PERSON_6 = 27,
    ENEMY_STRONG_FOOT_JETS = 28,
    ENEMY_RIFLE_GUARD = 29,
    ENEMY_LAUNCHER_GUARD = 30,
    ENEMY_GUARD = 31,
    ENEMY_STRONG_JET_PACK = 32,
    ENEMY_LEAPER = 33,
    ENEMY_RUSH_JET_PACK = 34,
    ENEMY_DIVER = 35,
    ENEMY_HEAVY = 36,
    ENEMY_FLOATING_DIVER = 37,
    ENEMY_TURRET_GUNNER = 38,
    ENEMY_LANDED_JET_PACK = 39,
    ENEMY_WATER_BIKE_RIDER = 40,
    ENEMY_VEHICLE_LAUNCHER_GUARD = 41,
    ENEMY_RUNAWAY = 42,
    ENEMY_BOSS_GUNNER = 43,
    ENEMY_BIG_JET_PACK = 44,
    ENEMY_HOVERCRAFT_LEADER = 45,
    ENEMY_LEAPER_2 = 46,
    PERSON_TARGET_FLYER_2 = 47,
    ENEMY_HOVERCRAFT_CREW = 49
};

/* The kinds of placed_enemy_create. */
enum {
    PLACED_SOLDIER = 0,
    PLACED_JET_PACK = 1,
    PLACED_BIKE = 2,
    PLACED_BIG_BIKE = 3,
    PLACED_FOOT_JETS = 4,
    PLACED_LEAPER = 5,
    PLACED_WATER_BIKE = 6,
    PLACED_DIVER = 7,
    PLACED_SOLDIER_ON_SCREEN = 10,
    PLACED_STANDING_SOLDIER = 11,
    PLACED_TANK = 15,
    PLACED_TURRET = 17,
    PLACED_BROKEN_SOLDIER = 18,
    PLACED_RIFLE_GUARD = 25,
    PLACED_GUARD = 26,
    PLACED_LAUNCHER_GUARD = 27,
    PLACED_RUNAWAY = 28,
    PLACED_STRONG_JET_PACK = 29,
    PLACED_BIG_JET_PACK = 30,
    PLACED_LANDED_JET_PACK = 31,
    PLACED_STRONG_JET_PACK_2 = 32,
    PLACED_BIG_JET_PACK_2 = 33,
    PLACED_STRONG_FOOT_JETS = 34,
    PLACED_RUSH_JET_PACK = 35,
    PLACED_FLOATING_DIVER = 36,
    PLACED_HOVERCRAFT_LEADER = 37,
    PLACED_HOVERCRAFT_LEADER_2 = 38,
    PLACED_PERSON = 42,
    PLACED_PERSON_2 = 43,
    PLACED_PERSON_3 = 44,
    PLACED_MARKED_FLYER = 45,
    PLACED_TARGET_FLYER = 46,
    PLACED_PERSON_6 = 47,
    PLACED_TARGET_FLYER_2 = 48
};

/* Bits of flags in Kind. */
enum {
    KIND_DROPS_WEAPON = 1,
    KIND_NOT_MOVED = 2
};

/* Bits of flags in Motion. */
enum {
    MF_CYCLE = 0x1, /* repeats, and goes on with the same leg */
    MF_TURN_MOVE = 0x2, /* turns to the direction of the movement */
    MF_AIM = 0x4,
    MF_TURN_QUICK = 0x8, /* as MF_TURN_MOVE, two times as fast */
    MF_FREE = 0x10, /* a new motion can start at any time */
    MF_RECOIL = 0x20,
    MF_HIT = 0x40,
    MF_NO_BLEND = 0x80,
    MF_LOOK_HEAD = 0x100,
    MF_LOOK_CHEST = 0x200,
    MF_TURN_AIM = 0x400,
    MF_STEADY = 0x800,
    MF_TURN_AWAY = 0x1000,
    MF_LOCKED = 0x2000, /* nothing can stop it */
    MF_FLY = 0x4000,
    MF_LOW = 0x8000, /* kneels, lies or rolls */
    MF_TURN_SLOW = 0x10000,
    MF_SLIDE = 0x20000,
    MF_STILL = 0x40000, /* does not move over the ground */
    MF_HALF_SLIP = 0x80000,
    MF_PITCH_AIM = 0x100000,
    MF_TURN_FAST = 0x200000
};

/* The values of modes in a civilian. All other values are CIVILIAN_WALK. */
enum {
    CIVILIAN_FLEE = 0,
    CIVILIAN_WALK = 1,
    CIVILIAN_HELD = 2,
    CIVILIAN_FREED = 3,
    CIVILIAN_FEAR_ENEMY = 4,
    CIVILIAN_STAY = 5,
    CIVILIAN_RIDE = 6
};

enum { ENEMY_SLOTS = 40, ENEMY_NO_ID = 32767 };

/* The height of the sea of Alcatraz. */
#define SEA_HEIGHT 80.0

/* What enemy_count, civilian_count, enemy_total and enemy_status take or return. */
enum { ENEMY_COUNT_ALL, ENEMY_COUNT_SOLID, ENEMY_COUNT_ALIVE };
enum { ENEMY_CREATED, ENEMY_REMOVED, ENEMY_KILLED };
enum { ENEMY_GONE = -1, ENEMY_FIGHTS, ENEMY_BLINKS, ENEMY_DIES };

/* stiff_time of a living enemy. A dead one counts down, and its body goes limp at 0. */
enum { ENEMY_STIFF = 9999 };

/* The values of detail. */
enum { ENEMY_NEAR, ENEMY_MIDDLE, ENEMY_FAR };

/* The values of enemy_layer. */
enum { ENEMY_LAYER_NONE, ENEMY_LAYER_NORMAL, ENEMY_LAYER_HIT };

/* The flags of the motion that an enemy plays. */
#define MOTION_FLAGS(p) (motion_table[(p)->motion].flags)

extern const Motion motion_table[];
extern const Kind enemy_kinds[];
extern const WeaponModel weapon_models[];
extern const u16 enemy_hit_motions[][4][2][16];
extern const u16 enemy_down_hit_motions[4][2][16];
extern const u32 enemy_eye_flash_count;
extern s32 attack_flash_models[];
extern const Joint body_joints[][16];
extern const s32 empty_parts_type2[];
extern const s32 empty_parts_type5[];
extern const s32 empty_parts_type3[];
extern const s32 soldier_broken_parts[];
extern const s32 light_flyer_parts[];
extern const s32 soldier_parts[];
extern const s32 soldier3_parts[];
extern const s32 soldier2_parts[];
extern const s32 flyer_parts[];
extern const s32 air_bike_parts[];
extern const s32 slider2_parts[];
extern const s32 slider_broken_parts[];
extern const s32 soldier_parts_far[];
extern const s32 flyer_parts_far[];
extern const s32 air_bike_parts_far[];
extern const s32 slider2_parts_far[];
extern const s32 target_flyer_parts[];
extern const s32 marked_flyer_parts[];
extern const s32 person1_parts[];
extern const s32 person2_parts[];
extern const s32 person3_parts[];
extern const s32 person4_parts[];
extern const s32 person5_parts[];
extern const s32 person1_parts_far[];
extern const s32 person2_parts_far[];
extern const s32 person3_parts_far[];
extern const s32 person4_parts_far[];
extern const s32 person5_parts_far[];
extern const s32 person6_parts[];
extern const s32 slider_parts[];
extern const s32 slider_parts_far[];
extern const s32 flyer2_parts[];
extern const s32 flyer2_parts_far[];
extern const s32 rifle_soldier_parts[];
extern const s32 rifle_soldier_parts_far[];
extern const s32 dive_soldier_parts[];
extern const s32 dive_soldier_parts_far[];
extern const s32 launcher_soldier_parts[];
extern const s32 launcher_soldier_parts_far[];
extern const s32 flyer_broken_parts[];
extern const s32 flyer2_broken_parts[];
extern const s32 flyer_broken_parts_far[];
extern const s32 flyer2_broken_parts_far[];
extern const s32 soldier_broken_parts_far[];
extern const s32 diver_parts[];
extern const s32 diver_parts_far[];
extern const s32 heavy_parts[];
extern const s32 heavy_broken_parts[];
extern const s32 enemy_shadow_models[];
extern const s32 enemy_shadow_models_far[];
extern const s32 leaper_parts[];
extern const s32 leaper_parts_far[];
extern const s32 leaper_broken_parts[];
extern const s32 leaper_broken_parts_far[];
extern const s32 diver_broken_parts[];
extern const s32 diver_broken_parts_far[];
extern const s32 arm_gun_flyer_parts[];
extern const s32 arm_gun_flyer_parts_far[];
extern const s32 vehicle_rider_parts[];
extern const s32 leaper2_parts[];
extern const s32 leaper2_parts_far[];
extern const s32 target_flyer2_parts[];
extern const s32 water_bike_parts[];
extern const s32 water_bike_parts_far[];
extern s32 motion_count;
extern u32 frame_count;
extern s32 enemy_layer_hit;
extern f32 enemy_fatal_speed;
extern s32 enemy_layer_normal;
extern f32 enemy_wait_rate;
extern f32 enemy_motion_rate;
extern f32 enemy_motion_rate_time;
extern s32 enemy_models_drawn;
extern s32 enemy_formation_angle;
extern s32 enemy_hit_models_drawn;
extern f32 gravity_double;
extern s32 enemy_hit_models_left;
extern s32 enemy_models_left;
extern s32 enemy_blink_phase;
extern f32 enemy_distances[][40];
extern Enemy *enemy_list;
extern Enemy *enemy_slots[];
extern f32 body_gravity;
extern f32 body_lift;
extern s32 enemy_layer;
extern s32 frame_time;

extern void enemy_part_draw(Part *part);
extern void enemy_draw();
extern void enemy_move_draw();
extern s32 enemy_parts_break_run();
extern void enemy_list_init(void);
extern Enemy *enemy_find(s32 id);
extern void enemy_totals_clear(void);
extern void enemy_total_add();
extern s32 enemy_count();
extern void enemy_count_update(void);
extern s32 enemy_slot_take();
extern void enemy_distances_update();
extern void enemy_distances_run(void);
extern void enemy_feelings_clear(void);
extern void enemy_scare_all(void);
extern void enemy_send_all();
extern void enemy_send_all_value();
extern void enemy_home_set_all();
extern Part *enemy_part_find(s32 type, Enemy *p);
extern void enemy_weapon_choose();
extern void enemy_take_prop();
extern void enemy_take_hostage();
extern void enemy_part_models_set();
extern void enemy_init();
extern Enemy *enemy_create(f32 x, f32 y, f32 z, s32 angle_x, s32 angle_y, s32 angle_z, Vehicle *parent, s32 type);
extern s32 enemy_create_id(f32 x, f32 y, f32 z, s32 angle_x, s32 angle_y, s32 angle_z, Vehicle *parent, s32 type);

extern void body_physics_run();

extern void motion_blend();
extern void motion_start();
extern void motion_flinch();
extern void motion_run();
extern void motion_set();
extern void motion_lengths_init(void);

extern void ground_effect_show_at(const Vec *position, s32 effect, s32 angle, const Vec *size);
extern void bike_rider_draw_spray(Enemy *enemy);
extern void jet_pack_draw(Enemy *enemy);
extern void bike_rider_draw_flames(Enemy *enemy);
extern void foot_jets_draw(Enemy *enemy);
extern void enemy_draw_nothing(void);
extern void enemy_draw_splash(Enemy *enemy);
extern void big_bike_draw_flames(Enemy *enemy);
extern void person_draw_mark(Enemy *enemy);
extern void landing_dust_create();
extern void heavy_draw_spray(Enemy *enemy);
extern void big_jet_pack_draw(Enemy *enemy);

extern void enemy_die();
extern void enemy_blast();
extern void enemy_hit();
extern void enemy_hit_push_random(void);

extern void placed_enemy_create_free();

extern s32 enemy_and_boss_count(s32 level);
extern s32 always_ready(void);
#endif
