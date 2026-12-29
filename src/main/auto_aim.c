#include "translate.h"
#include "enemy.h"
#include "camera.h"
#include "vehicle.h"
#include "boss.h"
#include "shot.h"
#include "prop.h"
#include "ai.h"
#include "game.h"
#include "player.h"
#include "text.h"
#include "vector.h"

typedef struct { s32 x, y; } Step;
typedef struct { Vec position, velocity; } Track;

enum {
    TARGET_NONE,
    TARGET_FOUND,
    TARGET_WEAK,
    TARGET_FAR,
    TARGET_ENEMY
};

#define RESET -100
#define CENTER 128
#define SCREEN_END 255
#define SCREEN_BORDER 32
#define STEPS 8
#define STEP_DELAY 6
#define SHOT_DELAY 6
#define ENEMY_DELAY 10
#define LOST_TIME 10

extern Step auto_aim_steps[2][STEPS];

void auto_aim_update(s32 *, s32 *, s32);
void auto_aim_move(s32 *, s32 *, s32);

#define AT_MOST(speed, limit) speed = auto_aim_min(limit, speed)
#define AT_LEAST(speed, limit) speed = auto_aim_max(limit, speed)

#define PROJECT(wide, high) \
    distance = -atan2_radians(view.x, view.z); \
    dy = distance / (wide) * -128.0 + 128.0; \
    nearest = square_root(view.x * view.x + view.z * view.z); \
    dx = atan2_radians(view.y, nearest) / (high) * 128.0 + 128.0

#define AIM() \
    PROJECT(camera.zoom * 0.335, camera.zoom * 0.275)

#define AIM_WIDE() \
    PROJECT(camera.zoom * 0.335 * camera.aspect, camera.zoom * 0.275 * camera.aspect)

#define CLEAR_STEPS() \
    for (i = 0; i < STEPS; i++) { \
        auto_aim_steps[0][i].x = 0; \
        auto_aim_steps[0][i].y = 0; \
        auto_aim_steps[1][i].x = 0; \
        auto_aim_steps[1][i].y = 0; \
    }

s32 auto_aim_max(s32 a, s32 b)
{
    return a < b ? b : a;
}

s32 auto_aim_min(s32 a, s32 b)
{
    if (a < b)
        return a;
    return b;
}

f32 auto_aim_distance(Vec from, Vec to)
{
    VEC_SUB(from, to, from);
    return square_root(VEC_DOT(from, from));
}

s32 auto_aim_in_view(Vec *place)
{
    Vec view;
    f32 angle;

    camera_view_point(place, &view);
    angle = -atan2_radians(view.x, view.z);
    if (angle < camera.zoom * -0.45 || angle > camera.zoom * 0.45)
        return 0;
    angle = atan2_radians(view.y, square_root(view.x * view.x + view.z * view.z));
    if (angle < camera.zoom * -0.315 || angle > camera.zoom * 0.315)
        return 0;
    return 1;
}

void auto_aim_reset(void)
{
    s32 reset[4];

    reset[0] = RESET;
    auto_aim_update(reset, reset, 0);
    text_locate(5, 29);
}

void auto_aim_update(s32 *x, s32 *y, s32 player)
{
    auto_aim_move(x, y, player);
}

u16 auto_aim_enemy_id[2] = {
    0, 0,
};
u16 auto_aim_boss_id[2] = {
    0, 0,
};
u16 auto_aim_vehicle_id[2] = {
    0, 0,
};
u16 auto_aim_prop_id[2] = {
    0, 0,
};
s32 auto_aim_frame[2] = {
    0, 0,
};
s32 auto_aim_idle_time[2] = {
    0, 0,
};
s32 auto_aim_x[2] = {
    128, 128,
};
s32 auto_aim_y[2] = {
    128, 128,
};
s32 auto_aim_speed_x[2] = {
    0, 0,
};
s32 auto_aim_speed_y[2] = {
    0, 0,
};
s32 auto_aim_error_x[2] = {
    0, 0,
};
s32 auto_aim_error_y[2] = {
    0, 0,
};
s32 auto_aim_enemy_delay[2] = {
    0, 0,
};
s32 auto_aim_shot_delay[2] = {
    0, 0,
};
s32 auto_aim_drift_x[2] = {
    0, 0,
};
s32 auto_aim_drift_y[2] = {
    0, 0,
};
s32 auto_aim_lost_time[2] = {
    0, 0,
};
Track auto_aim_lost_track[2] = {
    { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
    { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
};
s32 auto_aim_center_x = 128;
s32 auto_aim_center_y = 128;

void auto_aim_move(s32 *x, s32 *y, s32 player)
{
    s32 i;
    Shot *shot, *near_shot;
    Enemy *enemy, *near_enemy;
    Boss *boss, *near_boss;
    s32 target;
    s32 dx, dy = 0;
    f32 nearest, distance;
    s32 old_id;
    Vec view;

    if (*x == RESET) {
        auto_aim_enemy_id[0] = 0;
        auto_aim_boss_id[0] = 0;
        auto_aim_prop_id[0] = 0;
        auto_aim_vehicle_id[0] = 0;
        auto_aim_enemy_id[1] = 0;
        auto_aim_boss_id[1] = 0;
        auto_aim_vehicle_id[1] = 0;
        auto_aim_prop_id[1] = 0;
        auto_aim_frame[1] = auto_aim_frame[0] = 0;
        auto_aim_x[1] = auto_aim_x[0] = CENTER;
        auto_aim_y[1] = auto_aim_y[0] = CENTER;
        auto_aim_speed_x[1] = auto_aim_speed_x[0] = 0;
        auto_aim_speed_y[1] = auto_aim_speed_y[0] = 0;
        auto_aim_center_x = CENTER;
        auto_aim_center_y = CENTER;
        auto_aim_error_x[1] = auto_aim_error_x[0] = 0;
        auto_aim_error_y[1] = auto_aim_error_y[0] = 0;
        auto_aim_enemy_delay[0] = auto_aim_enemy_delay[0] = 0;
        auto_aim_shot_delay[1] = auto_aim_shot_delay[0] = 0;
        auto_aim_idle_time[1] = auto_aim_idle_time[0] = 0;
        auto_aim_drift_x[1] = auto_aim_drift_x[0] = 0;
        auto_aim_drift_y[1] = auto_aim_drift_y[0] = 0;
        auto_aim_lost_time[1] = auto_aim_lost_time[0] = 0;
        CLEAR_STEPS();
        return;
    }

    near_enemy = 0;
    near_boss = 0;
    near_shot = 0;
    target = TARGET_NONE;
    if (auto_aim_frame[player] % 40 == 0) {
        auto_aim_error_x[player] = (random_next() - 16384) / 2500 - 2;
        auto_aim_error_y[player] = (random_next() - 16384) / 2500;
    }

    nearest = 180.0f;
    for (shot = shot_list; shot; shot = shot->older) {
        if (shot->passed == 0 && camera_sees(&shot->position) == 1) {
            distance = auto_aim_distance(player_position, shot->position);
            if (distance < nearest) {
                target = TARGET_FOUND;
                nearest = distance;
                near_shot = shot;
            }
        }
    }

    if (near_shot) {
        if (auto_aim_shot_delay[player] > SHOT_DELAY) {
            camera_view_point(&near_shot->position, &view);
            AIM();
            dx -= auto_aim_x[player];
            dy -= auto_aim_y[player];
            if (!(auto_aim_frame[player] & 1)) {
                if (dx > 4) {
                    auto_aim_speed_x[player] += 2;
                    if (dx > 50 && dx < 100)
                        AT_MOST(auto_aim_speed_x[player], 8);
                    else if (dx > 35)
                        AT_MOST(auto_aim_speed_x[player], 6);
                    else if (dx > 24)
                        AT_MOST(auto_aim_speed_x[player], 4);
                    else if (dx > 12)
                        AT_MOST(auto_aim_speed_x[player], 2);
                } else if (dx < -4) {
                    auto_aim_speed_x[player] -= 2;
                    if (dx < -50 && dx > -100)
                        AT_LEAST(auto_aim_speed_x[player], -8);
                    else if (dx < -35)
                        AT_LEAST(auto_aim_speed_x[player], -6);
                    else if (dx < -24)
                        AT_LEAST(auto_aim_speed_x[player], -4);
                    else if (dx < -12)
                        AT_LEAST(auto_aim_speed_x[player], -2);
                } else
                    auto_aim_speed_x[player] = 0;
                if (dy > 8) {
                    auto_aim_speed_y[player] += 2;
                    if (dy > 50 && dy < 100)
                        AT_MOST(auto_aim_speed_y[player], 8);
                    else if (dy > 35)
                        AT_MOST(auto_aim_speed_y[player], 6);
                    else if (dy > 24)
                        AT_MOST(auto_aim_speed_y[player], 4);
                    else if (dy > 12)
                        AT_MOST(auto_aim_speed_y[player], 2);
                } else if (dy < -8) {
                    auto_aim_speed_y[player] -= 2;
                    if (dy < -50 && dy > -100)
                        AT_LEAST(auto_aim_speed_y[player], -8);
                    else if (dy < -35)
                        AT_LEAST(auto_aim_speed_y[player], -6);
                    else if (dy < -24)
                        AT_LEAST(auto_aim_speed_y[player], -4);
                    else if (dy < -12)
                        AT_LEAST(auto_aim_speed_y[player], -2);
                } else if (dy > -4 && dy < 4)
                    auto_aim_speed_y[player] = 0;
            }

            CLEAR_STEPS();
            if (auto_aim_x[player] == 0 || auto_aim_x[player] == SCREEN_END)
                auto_aim_speed_x[player] = 0;
            if (auto_aim_y[player] == 0 || auto_aim_y[player] == SCREEN_END)
                auto_aim_speed_y[player] = 0;

            auto_aim_enemy_id[player] = 0;
            auto_aim_x[player] += auto_aim_speed_x[player];
            auto_aim_y[player] += auto_aim_speed_y[player];
            *x = auto_aim_max(auto_aim_x[player], 0);
            *x = auto_aim_min(auto_aim_y[player], SCREEN_END);
            *y = auto_aim_max(auto_aim_x[player], 0);
            *y = auto_aim_min(auto_aim_y[player], SCREEN_END);
        } else
            auto_aim_shot_delay[player]++;
    } else
        auto_aim_shot_delay[player] = 0;
    if (target == TARGET_NONE || target == TARGET_WEAK) {
        nearest = 500.0f;
        old_id = auto_aim_enemy_id[player];
        auto_aim_enemy_id[player] = 0;
        for (enemy = enemy_list; enemy; enemy = enemy->older) {
            if (camera_sees(&enemy->position) == 1) {
                distance = auto_aim_distance(player_position, enemy->position);
                if (auto_aim_frame[player] % 50 != 0) {
                    if (old_id != 0 && old_id == enemy->id) {
                        near_enemy = enemy;
                        auto_aim_enemy_id[player] = old_id;
                        if (distance > 200.0)
                            target = TARGET_FAR;
                        else
                            break;
                    }
                }
                if (distance < nearest) {
                    if (near_enemy && enemy->id == auto_aim_enemy_id[1 - player])
                        continue;
                    if (target == TARGET_FAR && distance > 70.0)
                        continue;
                    nearest = distance;
                    near_enemy = enemy;
                    auto_aim_enemy_id[player] = near_enemy->id;
                }
            }
        }
        if (!near_enemy) {
            for (enemy = enemy_list; enemy; enemy = enemy->older) {
                if (auto_aim_in_view(&enemy->position) == 1) {
                    distance = auto_aim_distance(player_position, enemy->position);
                    if (auto_aim_frame[player] % 50 != 0) {
                        if (old_id != 0 && old_id == enemy->id) {
                            near_enemy = enemy;
                            auto_aim_enemy_id[player] = old_id;
                            if (distance > 200.0)
                                target = TARGET_FAR;
                            else
                                break;
                        }
                    }
                    if (distance < nearest) {
                        if (near_enemy && enemy->id == auto_aim_enemy_id[1 - player])
                            continue;
                        if (target == TARGET_FAR && distance > 50.0)
                            continue;
                        nearest = distance;
                        near_enemy = enemy;
                        auto_aim_enemy_id[player] = near_enemy->id;
                    }
                }
            }
        }
        if (auto_aim_lost_time[player] > 0) {
            if (auto_aim_lost_time[player] > LOST_TIME)
                auto_aim_lost_time[player] = 0;
            else {
                text_locate(8, 30);
                VEC_INC(auto_aim_lost_track[player].position, auto_aim_lost_track[player].velocity);
                auto_aim_lost_time[player]++;
            }
        }
        if (auto_aim_lost_time[player] == 0 && near_enemy) {
            auto_aim_lost_track[player].position.x = near_enemy->position.x;
            auto_aim_lost_track[player].position.y = near_enemy->position.y;
            auto_aim_lost_track[player].position.z = near_enemy->position.z;
            auto_aim_lost_track[player].velocity.x = near_enemy->velocity.x;
            auto_aim_lost_track[player].velocity.y = near_enemy->velocity.y;
            auto_aim_lost_track[player].velocity.z = near_enemy->velocity.z;
        } else if (auto_aim_lost_time[player] == 0
                && (!near_enemy || auto_aim_enemy_delay[player] == 0) && old_id != 0)
            auto_aim_lost_time[player] = 1;
        if (near_enemy) {
            near_enemy->position.y += 12.0;
            camera_view_point(&near_enemy->position, &view);
            near_enemy->position.y -= 12.0;
            target = TARGET_ENEMY;
        }
        if (auto_aim_lost_time[player] > 0) {
            auto_aim_lost_track[player].position.y += 12.0;
            camera_view_point(&auto_aim_lost_track[player].position, &view);
            auto_aim_lost_track[player].position.y -= 12.0;
            target = TARGET_ENEMY;
        }
        if (target == TARGET_ENEMY) {
            AIM();
            dx = dx + auto_aim_error_x[player] - auto_aim_x[player];
            dy = dy + auto_aim_error_y[player] - auto_aim_y[player];
            if (!(auto_aim_frame[player] & 1)) {
                if (dx > 8) {
                    auto_aim_speed_x[player] += 1;
                    if (dx > 50 && dx < 100)
                        AT_MOST(auto_aim_speed_x[player], 8);
                    else if (dx > 35)
                        AT_MOST(auto_aim_speed_x[player], 6);
                    else if (dx > 22 && auto_aim_speed_x[player])
                        AT_MOST(auto_aim_speed_x[player], 4);
                    else if (dx > 8 && auto_aim_speed_x[player])
                        AT_MOST(auto_aim_speed_x[player], 2);
                } else if (dx < -8) {
                    auto_aim_speed_x[player] -= 1;
                    if (dx < -50 && dx > -100)
                        AT_LEAST(auto_aim_speed_x[player], -7);
                    else if (dx < -35)
                        AT_LEAST(auto_aim_speed_x[player], -6);
                    else if (dx < -22 && auto_aim_speed_x[player])
                        AT_LEAST(auto_aim_speed_x[player], -5);
                    else if (dx < -8 && auto_aim_speed_x[player])
                        AT_LEAST(auto_aim_speed_x[player], -2);
                } else if (dx > -8 && dx < 8)
                    auto_aim_speed_x[player] = 0;
                if (dy > 8) {
                    auto_aim_speed_y[player] += 1;
                    if (dy > 50 && dy < 100)
                        AT_MOST(auto_aim_speed_y[player], 8);
                    else if (dy > 35)
                        AT_MOST(auto_aim_speed_y[player], 6);
                    else if (dy > 22 && auto_aim_speed_y[player])
                        AT_MOST(auto_aim_speed_y[player], 4);
                    else if (dy > 8 && auto_aim_speed_y[player])
                        AT_MOST(auto_aim_speed_y[player], 2);
                } else if (dy < -8) {
                    auto_aim_speed_y[player] -= 1;
                    if (dy < -50 && dy > -100)
                        AT_LEAST(auto_aim_speed_y[player], -8);
                    else if (dy < -35)
                        AT_LEAST(auto_aim_speed_y[player], -6);
                    else if (dy < -22 && auto_aim_speed_y[player])
                        AT_LEAST(auto_aim_speed_y[player], -4);
                    else if (dy < -8 && auto_aim_speed_y[player])
                        AT_LEAST(auto_aim_speed_y[player], -2);
                } else if (dy > -8 && dy < 8)
                    auto_aim_speed_y[player] = 0;
            }
            if (auto_aim_enemy_id[player] != old_id)
                auto_aim_enemy_delay[player] = -1;
            if (auto_aim_enemy_delay[player] < ENEMY_DELAY && auto_aim_lost_time[player] == 0) {
                auto_aim_enemy_delay[player]++;
                auto_aim_speed_x[player] = auto_aim_speed_y[player] = 0;
            } else if (auto_aim_frame[player] % (random_next() % 20 + 10) == 0) {
                auto_aim_x[player] += random_next() % 5 - 2;
                auto_aim_y[player] += random_next() % 7 - 3;
            }
            target = TARGET_FOUND;
        } else {
            auto_aim_enemy_id[player] = 0;
            auto_aim_enemy_delay[player] = 0;
        }
    }

    if (target == TARGET_NONE || target == TARGET_WEAK) {
        nearest = 8000.0f;
        for (boss = boss_list; boss; boss = boss->older) {
            if (auto_aim_in_view(&boss->center) == 1) {
                distance = auto_aim_distance(player_position, boss->center);
                if (auto_aim_frame[player] % 120 != 0 && auto_aim_boss_id[player] != 0
                        && auto_aim_boss_id[player] == boss->id) {
                    near_boss = boss;
                    break;
                }
                if (distance < nearest && (!near_boss || boss->id != auto_aim_boss_id[1 - player])) {
                    nearest = distance;
                    near_boss = boss;
                    auto_aim_boss_id[player] = near_boss->id;
                }
            }
        }
        if (near_boss) {
            camera_view_point(&near_boss->center, &view);
            AIM();
            dx = dx + auto_aim_error_x[player] / 4 - auto_aim_x[player];
            dy = dy + auto_aim_error_x[player] / 4 - auto_aim_y[player];
            if (!(auto_aim_frame[player] & 1)) {
                if (dx > 10) {
                    auto_aim_speed_x[player] += 1;
                    if (dx > 50)
                        AT_MOST(auto_aim_speed_x[player], 8);
                    else if (dx > 35)
                        AT_MOST(auto_aim_speed_x[player], 6);
                    else if (dx > 22)
                        AT_MOST(auto_aim_speed_x[player], 4);
                    else if (dx > 12 && auto_aim_speed_x[player])
                        AT_MOST(auto_aim_speed_x[player], 3);
                } else if (dx < -10) {
                    auto_aim_speed_x[player] -= 1;
                    if (dx < -50)
                        AT_LEAST(auto_aim_speed_x[player], -8);
                    else if (dx < -35)
                        AT_LEAST(auto_aim_speed_x[player], -6);
                    else if (dx < -22)
                        AT_LEAST(auto_aim_speed_x[player], -4);
                    else if (dx < -12 && auto_aim_speed_x[player])
                        AT_LEAST(auto_aim_speed_x[player], -3);
                } else if (dx > -8 && dx < 8) {
                    if (auto_aim_speed_x[player] > 0)
                        auto_aim_speed_x[player]--;
                    else if (auto_aim_speed_x[player] < 0)
                        auto_aim_speed_x[player]++;
                }
                if (dy > 10) {
                    auto_aim_speed_y[player] += 1;
                    if (dy > 60)
                        AT_MOST(auto_aim_speed_y[player], 8);
                    else if (dy > 35)
                        AT_MOST(auto_aim_speed_y[player], 6);
                    else if (dy > 22)
                        AT_MOST(auto_aim_speed_y[player], 4);
                    else if (dy > 12 && auto_aim_speed_y[player])
                        AT_MOST(auto_aim_speed_y[player], 3);
                } else if (dy < -10) {
                    auto_aim_speed_y[player] -= 1;
                    if (dy < -60)
                        AT_LEAST(auto_aim_speed_y[player], -8);
                    else if (dy < -35)
                        AT_LEAST(auto_aim_speed_y[player], -6);
                    else if (dy < -22)
                        AT_LEAST(auto_aim_speed_y[player], -4);
                    else if (dy < -12 && auto_aim_speed_y[player])
                        AT_LEAST(auto_aim_speed_y[player], -3);
                } else if (dy > -8 && dy < 8)
                    auto_aim_speed_y[player] = 0;
            }
            if (auto_aim_frame[player] % 10 == 0) {
                auto_aim_x[player] += random_next() % 3 - 1;
                auto_aim_y[player] += random_next() % 5 - 2;
            }
            target = TARGET_FOUND;
        } else
            auto_aim_boss_id[player] = 0;
    }

    if (target == TARGET_NONE) {
        if (auto_aim_x[player] < SCREEN_BORDER)
            auto_aim_speed_x[player] = auto_aim_min(auto_aim_speed_x[player] + 1, 4);
        else if (auto_aim_x[player] > SCREEN_END - SCREEN_BORDER)
            auto_aim_speed_x[player] = auto_aim_max(auto_aim_speed_x[player] - 1, -4);
        else if (auto_aim_speed_x[player] < 0)
            auto_aim_speed_x[player] = auto_aim_min(auto_aim_speed_y[player] + 1, 4);
        else if (auto_aim_speed_x[player] > 0)
            auto_aim_speed_x[player] = auto_aim_max(auto_aim_speed_x[player] - 1, -4);
        if (auto_aim_y[player] < SCREEN_BORDER)
            auto_aim_speed_y[player]++;
        else if (auto_aim_y[player] > SCREEN_END - SCREEN_BORDER)
            auto_aim_speed_y[player]--;
        else if (auto_aim_speed_y[player] < 0)
            auto_aim_speed_y[player]++;
        else if (auto_aim_speed_y[player] > 0)
            auto_aim_speed_y[player]--;
        if (auto_aim_idle_time[player] % 20 == 0) {
            if (random_next() > 10000) {
                auto_aim_drift_x[player] = random_next() % 7 - 3;
                auto_aim_drift_y[player] = random_next() % 7 - 3;
            } else {
                auto_aim_drift_x[player] = 0;
                auto_aim_drift_y[player] = 0;
            }
        }
        if (!(auto_aim_frame[player] & 1)) {
            if (auto_aim_drift_x[player] - auto_aim_speed_x[player] > 0)
                auto_aim_speed_x[player] = auto_aim_min(auto_aim_speed_x[player] + 1,
                    auto_aim_drift_x[player]);
            else if (auto_aim_drift_x[player] - auto_aim_speed_x[player] < 0)
                auto_aim_speed_x[player] = auto_aim_max(auto_aim_speed_x[player] - 1,
                    auto_aim_drift_x[player]);
            if (auto_aim_drift_y[player] - auto_aim_speed_y[player] > 0)
                auto_aim_speed_y[player] = auto_aim_min(auto_aim_speed_y[player] + 1,
                    auto_aim_drift_y[player]);
            else if (auto_aim_drift_y[player] - auto_aim_speed_y[player] < 0)
                auto_aim_speed_y[player] = auto_aim_max(auto_aim_speed_y[player] - 1,
                    auto_aim_drift_y[player]);
        }
        auto_aim_idle_time[player]++;
    } else
        auto_aim_idle_time[player] = 0;

    auto_aim_steps[player][auto_aim_frame[player] % STEP_DELAY].x = auto_aim_speed_x[player];
    auto_aim_steps[player][auto_aim_frame[player] % STEP_DELAY].y = auto_aim_speed_y[player];
    if (auto_aim_frame[player] > 8) {
        auto_aim_x[player] += auto_aim_steps[player][(auto_aim_frame[player] + 1) % STEP_DELAY].x;
        auto_aim_y[player] += auto_aim_steps[player][(auto_aim_frame[player] + 1) % STEP_DELAY].y;
    }

    if (auto_aim_x[player] == 0 || auto_aim_x[player] == SCREEN_END)
        auto_aim_speed_x[player] = 0;
    if (auto_aim_y[player] == 0 || auto_aim_y[player] == SCREEN_END)
        auto_aim_speed_y[player] = 0;

    *x = auto_aim_x[player];
    *y = auto_aim_y[player];
    auto_aim_frame[player]++;
    *x = auto_aim_max(*x, 0);
    *x = auto_aim_min(*x, SCREEN_END);
    *y = auto_aim_max(*y, 0);
    *y = auto_aim_min(*y, SCREEN_END);
}

void auto_aim_nearest(s32 *x, s32 *y)
{
    s32 dx = 0, dy = 0;
    Shot *shot, *near_shot;
    Enemy *enemy, *near_enemy;
    Vehicle *vehicle, *near_vehicle;
    Prop *prop, *near_prop;
    Boss *boss, *near_boss;
    s32 target;
    f32 view_limit;
    f32 nearest, distance;
    Vec view;

    view_limit = stages_played * 0.1 + 0.23;
    if (view_limit > 0.27)
        view_limit = 0.27;
    if (*x == RESET)
        return;
    near_enemy = 0;
    near_boss = 0;
    near_shot = 0;
    near_prop = 0;
    near_vehicle = 0;
    target = TARGET_NONE;
    nearest = 4000.0f;
    for (shot = shot_list; shot; shot = shot->older) {
        if (camera_sees(&shot->position) == 1) {
            distance = auto_aim_distance(player_position, shot->position);
            if (distance < nearest) {
                target = TARGET_FOUND;
                nearest = distance;
                near_shot = shot;
            }
        }
    }

    if (near_shot) {
        Vec aim;

        VEC_ADD(aim, near_shot->position, near_shot->velocity);
        camera_view_point(&aim, &view);
        AIM_WIDE();
    }

    if (target == TARGET_NONE) {
        nearest = 5000.0f;
        for (enemy = enemy_list; enemy; enemy = enemy->older) {
            if (camera_sees(&enemy->position) == 1) {
                distance = auto_aim_distance(player_position, enemy->position);
                if (distance < nearest) {
                    target = TARGET_FOUND;
                    near_enemy = enemy;
                    nearest = distance;
                }
            }
        }
        if (near_enemy) {
            {
                Vec aim;

                aim = near_enemy->velocity;
                VEC_SCALE(aim, 1.0);
                if (!(random_next() & 1)) {
                    VEC_INC(aim, near_enemy->parts[PART_HEAD].pos);
                } else {
                    VEC_INC(aim, near_enemy->center);
                }
                camera_view_point(&aim, &view);
            }
            AIM_WIDE();
        }
        if (target == TARGET_NONE) {
            nearest = 8000.0f;
            for (boss = boss_list; boss; boss = boss->older) {
                if (auto_aim_in_view(&boss->center) == 1) {
                    distance = auto_aim_distance(player_position, boss->center);
                    if (distance < nearest) {
                        target = TARGET_FOUND;
                        near_boss = boss;
                        nearest = distance;
                    }
                }
            }
            if (near_boss) {
                camera_view_point(&near_boss->center, &view);
                AIM_WIDE();
            }
            if (target == TARGET_NONE) {
                nearest = 8000.0f;
                for (vehicle = vehicle_list; vehicle; vehicle = vehicle->older) {
                    if (vehicle->health < 32767) {
                        if (camera_sees(&vehicle->position) == 1) {
                            distance = auto_aim_distance(player_position, vehicle->position);
                            if (distance < nearest) {
                                target = TARGET_FOUND;
                                near_vehicle = vehicle;
                                nearest = distance;
                            }
                        }
                    }
                }
                if (near_vehicle) {
                    near_vehicle->position.y += 20.0;
                    camera_view_point(&near_vehicle->position, &view);
                    near_vehicle->position.y -= 20.0;
                    AIM_WIDE();
                }
                if (target == TARGET_NONE) {
                    nearest = 8000.0f;
                    for (prop = prop_list; prop; prop = prop->older) {
                        if (camera_sees(&prop->position) == 1) {
                            distance = auto_aim_distance(player_position, prop->position);
                            if (distance < nearest) {
                                target = TARGET_FOUND;
                                near_prop = prop;
                                nearest = distance;
                            }
                        }
                    }
                    if (near_prop) {
                        near_prop->position.y += 8.0;
                        camera_view_point(&near_prop->position, &view);
                        near_prop->position.y -= 8.0;
                        AIM_WIDE();
                    }
                    if (target == TARGET_NONE) {
                        dy = CENTER;
                        dx = CENTER;
                    }
                }
            }
        }
    }

    dx = auto_aim_min(auto_aim_max(dx, 0), SCREEN_END);
    dy = auto_aim_min(auto_aim_max(dy, 0), SCREEN_END);
    *x = dx;
    *y = dy;
}
