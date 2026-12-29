#ifndef CAMERA_H
#define CAMERA_H

#include "matrix.h"

typedef struct {
    Vec position;
    Vec velocity;
    Angles rotation;
    Angles spin;
    f32 zoom;
    f32 spare1;
    f32 spare2;
    f32 aspect;
    Matrix matrix;
    Matrix heading;
    Matrix pose;
    f32 distance;
    f32 low;
    f32 height;
    f32 damping;
    f32 high;
    f32 drag;
    f32 spare3;
    f32 spring;
    f32 seat_pull;
    f32 gain_y;
    f32 gain_x;
    Vec turn;
    f32 friction;
    Vec aim;
    Vec old_aim;
    u16 target;
    s16 lock;
    s16 wait;
    u16 next;
    Vec goal;
    s32 spare4;
    s16 mode;
    s16 timer;
    s16 frame;
    s16 side;
    s16 charge;
    s16 delay;
    f32 speed;
    s16 left;
    s16 top;
    s16 right;
    s16 bottom;
    u16 vehicle;
    Vec seat;
    f32 angle_x;
    f32 angle_y;
} Camera;

/* Values of mode. */
typedef enum {
    CAMERA_FIXED = -2,
    CAMERA_PATH = -1,
    CAMERA_FOLLOW,
    CAMERA_DODGE,
    CAMERA_LONG_DODGE,
    CAMERA_BRAKE,
    CAMERA_WAIT
} CameraMode;

/* Values of side: the lever that started the dodge. */
enum { SIDE_RIGHT = -1, SIDE_NONE, SIDE_LEFT };

extern Camera camera;

extern s32 extra_room;
extern u16 levers_held[2];
extern s32 sight_count;
extern s32 sight_room;
extern s32 effect_layer_budget;
extern s32 overlay_layer;
extern s32 effect_layer_count;
extern u32 effect_layer;
extern Vec player_drift;
extern s32 world_layer;
extern s32 extra_count;
extern s32 mark_count;
extern Angles player_angles;
extern s32 mark_room;
extern s32 flash_count;
extern s32 flash_room;
extern Vec player_velocity;
extern Vec camera_direction;
extern f32 camera_tan_y;
extern Vec *camera_path_target_velocity;
extern f32 camera_tan_x;
extern Vec *camera_path_velocity;

extern void camera_view_point();
extern s32 camera_screen_point();
extern s32 camera_sees();
extern s32 camera_misses();
extern s32 camera_sees_center();
extern s32 camera_line_clear();
extern void camera_start(void);
extern void camera_init(void);
extern void camera_debug_move(void);
extern void camera_layers_open(void);
extern void camera_run(void);
extern void camera_target_hit();
extern void camera_target_release();
extern void camera_shake_side(void);
#endif
