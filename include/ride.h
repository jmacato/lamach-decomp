#ifndef RIDE_H
#define RIDE_H

#include "types.h"
#include "path.h"

/* What ride_update_path moves: the eye and the look point, or only one of them. */
#define PATH_FULL 0
#define PATH_LOOK_ONLY 1
#define PATH_EYE_ONLY 0x80000000

extern void ride_init(void);
extern void ride_start(void);
extern void ride_update(void);
extern void ride_join_path(f32 *time, f32 end);
extern void ride_get_position(Vec *position);
extern f32 ride_get_speed(void);
extern void ride_mark_on(void);
extern void ride_mark_off(void);

/* The numbers for ride_set_rate: how fast the camera goes to its place. */
enum {
    RIDE_RATE_START, RIDE_RATE_DEFAULT = 8, RIDE_RATE_LAST_NORMAL, RIDE_RATE_FAST, RIDE_RATE_SLOW, RIDE_RATE_COUNT
};

extern void ride_set_rate(u32 mode);
extern void ride_set_max_turn(s32 speed);
extern void ride_set_target();
extern void ride_ease_start(f32 distance, f32 *target, s32 time);
extern void ride_set_look_ahead(f32 time);
extern Vec *ride_start_path(const CameraPath *path, f32 time, f32 step);
extern void ride_update_path(const CameraPath *path, f32 time, f32 step, s32 eye_only, s32 mode);
extern s32 ride_is_ready(void);
extern void ride_clear_look_point(void);
extern void ride_set_look_point();
extern void ride_set_move_point(Vec *position);
extern void ride_move_fast_to();
extern void ride_move_slow_to();
extern void ride_release(void);
extern void ride_set_look_at_path(s32 on);
extern void ride_set_brake(s32 on);
extern void ride_limit_move_point(void);
extern void ride_set_height_limits(f32 top, f32 bottom);
extern void ride_set_floor_distance(f32 height);
extern void ride_set_height_sway(s32 on);
extern void ride_set_height(f32 height);
extern void ride_fly_level(void);
extern void ride_fly_above(void);
extern void ride_fly_high(void);
extern void ride_drift_start();

/* The numbers for wave_script_start. */
enum {
    WAVES_LA_PART_1, WAVES_YOSEMITE_DEPOT, WAVES_YOSEMITE_TRAIN, WAVES_VEGAS, WAVES_LA_PART_2,
    WAVES_ALCATRAZ, WAVES_VALLEY
};

extern void wave_script_start(s32 number);
extern void wave_script_stop(void);
extern void wave_cue_run(f32 time);
extern void wave_send_enemies_home(void);
extern s32 wave_script_run(void);
#endif
