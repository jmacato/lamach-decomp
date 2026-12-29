#include "translate.h"
#include "boss.h"
#include "rom/motion.h"

const BossMotion boss_yosemite_motions[] = {
    { boss_yosemite_rest, 2 },
    { boss_yosemite_rest, 2 },
    { boss_yosemite_rest, 2 },
    { boss_yosemite_attack_1, 200 },
    { boss_yosemite_attack_2, 200 },
    { boss_yosemite_attack_3, 220 },
    { boss_yosemite_attack_4, 220 },
    { boss_yosemite_attack_5, 230 },
    { boss_yosemite_attack_6, 230 },
    { boss_yosemite_attack_7, 230 },
    { boss_yosemite_attack_8, 230 },
    { 0, 0 },
};

const BossMotion boss_yosemite_right_arm_motions[] = {
    { boss_yosemite_right_arm_rest, 2 },
    { boss_yosemite_right_arm_1, 30 },
    { boss_yosemite_right_arm_2, 40 },
    { boss_yosemite_right_arm_attack_1, 200 },
    { boss_yosemite_right_arm_attack_2, 200 },
    { boss_yosemite_right_arm_attack_3, 220 },
    { boss_yosemite_right_arm_attack_4, 220 },
    { boss_yosemite_right_arm_attack_5, 230 },
    { boss_yosemite_right_arm_attack_6, 230 },
    { boss_yosemite_right_arm_attack_7, 230 },
    { boss_yosemite_right_arm_attack_6, 230 },
    { 0, 0 },
};

const BossMotion boss_yosemite_left_arm_motions[] = {
    { boss_yosemite_left_arm_rest, 2 },
    { boss_yosemite_left_arm_1, 30 },
    { boss_yosemite_left_arm_2, 40 },
    { boss_yosemite_left_arm_attack_1, 200 },
    { boss_yosemite_left_arm_attack_2, 200 },
    { boss_yosemite_left_arm_attack_3, 220 },
    { boss_yosemite_left_arm_attack_4, 220 },
    { boss_yosemite_left_arm_attack_5, 230 },
    { boss_yosemite_left_arm_attack_6, 230 },
    { boss_yosemite_left_arm_attack_5, 230 },
    { boss_yosemite_left_arm_attack_8, 230 },
    { 0, 0 },
};

const BossMotion boss_yosemite_launcher_1_motions[] = {
    { boss_yosemite_right_launcher, 2 },
    { 0, 0 },
};

const BossMotion boss_yosemite_launcher_2_motions[] = {
    { boss_yosemite_left_launcher, 2 },
    { 0, 0 },
};

const BossMotion boss_yosemite_missile_motions[] = {
    { boss_yosemite_missile_drop, 2 },
    { boss_yosemite_missile_fly, 40 },
    { 0, 0 },
};

const BossMotion boss_aircraft_motions[] = {
    { boss_aircraft, 2 },
    { 0, 0 },
};

const BossMotion boss_aircraft_right_engine_motions[] = {
    { boss_aircraft_right_engine, 2 },
    { 0, 0 },
};

const BossMotion boss_aircraft_left_engine_motions[] = {
    { boss_aircraft_left_engine, 2 },
    { 0, 0 },
};

const BossMotion boss_drone_motions[] = {
    { boss_drone_fly, 2 },
    { boss_drone_attack, 180 },
    { 0, 0 },
};

const BossMotion boss_vegas_motions[] = {
    { boss_walker_0, 2 },
    { boss_walker_stand, 2 },
    { boss_walker_2, 60 },
    { boss_walker_walk, 60 },
    { boss_walker_4, 60 },
    { boss_walker_5, 60 },
    { boss_walker_6, 60 },
    { boss_walker_7, 60 },
    { boss_walker_8, 60 },
    { boss_walker_9, 60 },
    { boss_walker_land, 60 },
    { boss_walker_fall, 80 },
    { boss_walker_12, 60 },
    { boss_walker_turn_right, 60 },
    { boss_walker_14, 60 },
    { boss_walker_turn_left, 60 },
    { boss_walker_16, 60 },
    { boss_walker_17, 60 },
    { boss_walker_gun_down, 30 },
    { boss_walker_19, 30 },
    { boss_walker_20, 30 },
    { boss_walker_gun_up, 30 },
    { boss_walker_gun_up_2, 30 },
    { boss_walker_walk_right, 30 },
    { boss_walker_walk_left, 30 },
    { boss_walker_25, 30 },
    { boss_walker_26, 30 },
    { boss_walker_27, 30 },
    { boss_walker_28, 30 },
    { boss_walker_29, 30 },
    { boss_walker_30, 30 },
    { boss_walker_die, 60 },
    { boss_walker_die_early, 60 },
};
