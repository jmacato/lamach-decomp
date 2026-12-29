#ifndef STAGE_H
#define STAGE_H

#include "enemy.h"
#include "vehicle.h"

extern s32 scene_time;
extern f32 draw_distance;
extern s32 time_limit;
extern s32 difficulty;
extern s32 difficulty_rank;
extern s32 stage_end_flags;
extern s32 vegas_boss_started;

extern void alcatraz_boss_draw(Enemy *boss);
extern void alcatraz_boss_run();

extern void alcatraz_speech_start(void);
extern void alcatraz_mark_on(void);
extern void alcatraz_mark_off(void);
extern void alcatraz_ride_slow_down(void);
extern void alcatraz_hovercraft_start(void);
extern void alcatraz_boss_scene_start(void);
extern void alcatraz_destroy_first_gun(void);
extern void alcatraz_destroy_second_gun(void);
extern void alcatraz_destroy_fourth_gun(void);
extern void alcatraz_intro_path_stop(void);
extern void alcatraz_path_stop(void);
extern void alcatraz_path_start_next(void);
extern void alcatraz_circle_start();
extern void alcatraz_start(void);

extern void stage_test_start(void);

extern void stage_load();
extern void stage_function_install(void);
extern void stage_choose_by_list();
extern void stage_next_state(void);
extern void difficulty_time_reset(void);
extern void difficulty_start(void);
extern void difficulty_lower(void);
extern void difficulty_raise_by_lives();
extern void stage_time_run();
extern void stage_update_none(void);

extern void stage_results_clear(void);
extern void stage_end_allow(void);
extern void stage_end(void);
extern s32 stage_is_completed();

extern void vegas_speech_start(void);
extern void vegas_path_start(void);
extern void vegas_boss_start(void);
extern void vegas_start_second_helicopters(void);
extern void vegas_start_third_helicopters(void);
extern void vegas_start(void);

extern void texture_list_clear(void);
extern void polygon_data_clear(void);
extern s32 stage_graphics_load();
extern void polygon_data_run(void);
extern void texture_list_run(void);
extern const u32 *texture_list_position(void);
extern s32 texture_list_sent_count(void);
extern void texture_list_prepare();
extern s32 texture_list_current(void);
extern void texture_list_init(void);

extern void yosemite_speak_in_depot(void);
extern void yosemite_zones_draw(Vehicle *vehicle);
extern void yosemite_start_at_boss(void);
extern void yosemite_start_after_train(void);
extern void yosemite_start(void);

extern void los_angeles_scene_draw(Vehicle *vehicle);
extern void los_angeles_boss_check_end(void);
extern void los_angeles_boss_camera_step_back(void);
extern void los_angeles_look_at_enemies(void);
extern void los_angeles_look_along_path(void);
extern void los_angeles_end_pause(void);
extern void los_angeles_stop_waves(void);
extern void los_angeles_start(void);

extern void la_ground_draw(Vehicle *ground);
extern void la_ground_stop(Vehicle *ground);
extern void la_draw_demo_city(s32 hide_tower);
extern Vehicle **la_create_helicopter(s32 (*check)(void), f32 speed, s32 number);
extern void la_create_traffic(void);
extern void la_remove_wrecks(void);
extern void la_change_traffic(void);
extern void la_boss_traffic_start(void);
extern void la_traffic_start(void);
extern void la_create_sign(void);
extern void la_create_start_place(Vehicle *parent);
extern void la_remove_start_place(void);
extern void la_create_posts(void);
extern void la_create_street_objects(void);
extern void la_remove_street_objects(void);
extern void la_create_bodies(void);
extern void la_remove_bodies(void);
extern void la_show_briefing(void);

extern void yosemite_create_tower(Vehicle *parent, s32 (*can_fall)(void));
extern Vehicle **yosemite_create_train(Vehicle *parent, f32 frame, f32 speed, s32 (*first_open)(void),
    s32 (*second_open)(void), s32 (*third_open)(void), s32 (*guns_active)(void));
extern void yosemite_create_start_objects(Vehicle *parent);
extern void yosemite_create_valley_drums(Vehicle *parent);
extern void yosemite_create_valley_crates(Vehicle *parent);
extern void yosemite_draw_start_block(void);
extern void yosemite_show_briefing(void);

/* A group in the node list of the stage: the sky and the far ground. */
enum { NODES_LA_BACKGROUND = 0x62620 };

extern void vegas_ground_draw(Vehicle *ground);
extern void vegas_create_street_lights(void);
extern Vehicle **vegas_create_first_helicopters(s32 (*is_open)(void), f32 speed);
extern Vehicle **vegas_create_second_helicopters(s32 (*is_open)(void), f32 speed);
extern Vehicle **vegas_create_third_helicopters(s32 (*is_open)(void), f32 speed);
extern Vehicle **vegas_create_boss_helicopters(s32 (*is_open)(void), f32 speed);
extern void vegas_create_parked_cars(Vehicle *parent);
extern Vehicle *vegas_create_tank(s32 number);
extern void vegas_create_trucks(void);
extern void vegas_show_briefing(void);

extern void la_bonus_car_create();
extern void la_scenery_init();

extern void alcatraz_ground_draw(Vehicle *vehicle);
extern void alcatraz_destroy_gun(u32 number);
extern void alcatraz_create_gun_towers(void);
extern void alcatraz_create_bodies(void);
extern Vehicle *alcatraz_create_hovercraft(s32 (*can_leave)(void));
extern void alcatraz_create_warships(s32 (*can_move)(void));
extern void alcatraz_scenery_stop(Vehicle *ground);
extern void alcatraz_show_briefing(void);

extern void valley_alarm_enemies(void);
extern void valley_end_flight_start(void);
extern void valley_fly_high(void);
extern void valley_fly_very_high(void);
extern void valley_set_floor_distance(void);
extern void valley_start_siren(void);
extern void valley_leave_path(void);
extern void valley_path_stop(void);
extern void valley_path_join(void);
extern void valley_path_start_next(void);
extern void valley_start(void);

extern void crew_jump_out_both();
extern void crew_jump_out_one();
extern void crew_jump_out_soldiers();
extern void la_boss_battle_start(void);
extern void la_street_props_create(void);
#endif
