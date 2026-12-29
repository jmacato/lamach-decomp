#include "translate.h"
#include "enemy.h"
#include "boss.h"
#include "camera.h"
#include "task.h"
#include "message.h"
#include "game.h"
#include "ai.h"
#include "civilian.h"
#include "layer.h"
#include "stage.h"
#include "vector.h"

extern u32 civilian_first_living_id;
extern u32 civilian_first_id;
extern s32 civilian_count_all;
extern s32 civilian_count_solid;
extern s32 civilian_count_alive;

#define STEER(p, way, k) \
    ((p)->ai_vector.x += (way).x * (k), (p)->ai_vector.y += (way).y * (k), (p)->ai_vector.z += (way).z * (k))

void civilian_list_init(void)
{
    civilian_list = 0;
}

void civilian_list_add(Enemy *p)
{
    if (p) {
        if (civilian_list == 0) {
            p->newer = p->older = 0;
            civilian_list = p;
        } else {
            p->older = civilian_list;
            civilian_list->newer = p;
            p->newer = 0;
            civilian_list = p;
        }
        p->index = enemy_slot_take(p);
    }
}

void civilian_list_remove(Enemy *p)
{
    if (p) {
        message_send(p->id | MESSAGE_FOR_CHILDREN, MESSAGE_DELETE, 0);
        if (civilian_list == p) {
            civilian_list = p->older;
            if (p->older)
                p->older->newer = 0;
        } else if (p->newer) {
            p->newer->older = p->older;
            if (p->older)
                p->older->newer = p->newer;
        } else if (p->older) {
            p->older->newer = 0;
            civilian_list = p->older;
        } else {
            civilian_list = 0;
        }
        enemy_slots[p->index] = 0;
    }
}

Enemy *civilian_find(s32 id)
{
    Enemy *p;

    for (p = civilian_list; p; p = p->older) {
        if (!(p->flags & ACTOR_REMOVE) && p->id == id)
            return p;
    }
    return 0;
}

s32 civilian_count(s32 which)
{
    switch (which) {
    case ENEMY_COUNT_ALL:
        return civilian_count_all;
    case ENEMY_COUNT_SOLID:
        return civilian_count_solid;
    }
    return civilian_count_alive;
}

void civilian_count_update(void)
{
    Enemy *p;

    civilian_first_id = ENEMY_NO_ID;
    civilian_first_living_id = ENEMY_NO_ID;
    civilian_count_all = 0;
    civilian_count_solid = 0;
    civilian_count_alive = 0;
    for (p = civilian_list; p; p = p->older) {
        civilian_count_all++;
        if (p->id < civilian_first_id)
            civilian_first_id = p->id;
        if (!(p->state & FIGHTER_DEAD)) {
            civilian_count_alive++;
            if (p->id < civilian_first_living_id)
                civilian_first_living_id = p->id;
        }
        if (!(p->state & FIGHTER_BLINK))
            civilian_count_solid++;
    }
    if (civilian_first_id == ENEMY_NO_ID)
        civilian_first_id = 0;
    if (civilian_first_living_id == ENEMY_NO_ID)
        civilian_first_living_id = 0;
}

void civilian_send_all(s32 order)
{
    Enemy *p;

    for (p = civilian_list; p; p = p->older)
        message_send(p->id, order, 0);
}

void civilian_kill_all(void)
{
    Enemy *p;

    for (p = civilian_list; p; p = p->older)
        p->life = 0;
}

void civilian_run(Enemy *p)
{
    Command *command;

    if ((game_flags & GAME_END_PEOPLE) || (p->flags & ACTOR_REMOVE)) {
        civilian_list_remove(p);
        task_delete(p);
        return;
    }

    p->distance = vec_distance(&p->center, &camera.position);
    if (p->distance > 20.0f && camera_misses(&p->center)) {
        p->on_screen = p->visible = 0;
        p->safe_time = 30;
    } else {
        p->on_screen = p->visible = 1;
        if (p->distance < 20.0f)
            p->safe_time = 10;
        if (p->distance > 150.0f)
            p->safe_time = 10;
    }

    for (command = message_find(p->id, p->parent->id); command; command = message_find_next()) {
        switch (command->code) {
        case MESSAGE_DELETE:
            civilian_list_remove(p);
            task_delete(p);
            return;
        case MESSAGE_HIDE:
            p->flags |= ACTOR_ASLEEP;
            break;
        case MESSAGE_SHOW:
            p->flags &= ~ACTOR_ASLEEP;
            break;
        case MESSAGE_SET_PARENT:
            p->parent = actor_find(command->arg.value);
            break;
        case MESSAGE_PUSH_MODE:
            if (p->modes[0] != command->arg.value) {
                p->modes[2] = p->modes[1];
                p->modes[1] = p->modes[0];
                p->modes[0] = command->arg.value;
            }
            break;
        case MESSAGE_POP_MODE:
            p->modes[0] = p->modes[1];
            p->modes[1] = p->modes[2];
            break;
        case MESSAGE_SET_GOAL:
            p->goal = command->arg.vec;
            break;
        case MESSAGE_SET_POSITION:
            p->position = command->arg.vec;
            break;
        case MESSAGE_SET_VELOCITY:
            p->velocity = command->arg.vec;
            break;
        case MESSAGE_SET_HOME:
            p->home = command->arg.vec;
            break;
        case MESSAGE_MOVE_HOME:
            VEC_ADD(p->home, p->home, command->arg.vec);
            break;
        case MESSAGE_PUT_BODY: {
            Vec neck;
            Vec center;

            VEC_SUB(neck, p->parts[PART_NECK].pos, p->position);
            VEC_SUB(center, p->center, p->position);
            p->position = command->arg.vec;
            VEC_SUB(p->position, p->position, neck);
            VEC_ADD(p->center, p->position, center);
            p->velocity = vec_zero;
            break;
        }
        case MESSAGE_PLAY_MOTION:
            if (p->flags & ACTOR_ASLEEP)
                motion_set(p, command->arg.value);
            else
                motion_start(p, command->arg.value);
            break;
        case MESSAGE_KILL:
            p->life = 0;
            break;
        }
    }
    if ((game_flags & GAME_HIDE_PEOPLE) || (p->flags & ACTOR_ASLEEP))
        return;

    if (p->distance < 60.0f)
        p->detail = ENEMY_NEAR;
    else if (p->distance < 100.0f)
        p->detail = ENEMY_MIDDLE;
    else
        p->detail = ENEMY_FAR;
    if (MOTION_FLAGS(p) & MF_HIT) {
        SELECT_LAYER(enemy_layer_hit);
        enemy_layer = ENEMY_LAYER_HIT;
    } else {
        SELECT_LAYER(enemy_layer_normal);
        enemy_layer = ENEMY_LAYER_NORMAL;
    }

    if (!(game_flags & GAME_STOP_PEOPLE)) {
        p->age++;
        if (p->distance > draw_distance)
            p->flags |= ACTOR_REMOVE;
        if (p->distance < 700.0f && (p->index & 7) == (game_tick & 7)) {
            if (camera_line_clear(&p->center, p->id))
                p->unseen_time = 0;
            else
                p->unseen_time += 7;
        }
        if (p->safe_time > 0)
            p->safe_time--;
        if (p->update)
            p->update(p);

        if (p->state & FIGHTER_DEAD) {
            p->dead_time++;
            if (p->on_screen == 0)
                p->flags |= ACTOR_REMOVE;
            if (p->state & FIGHTER_BLINK) {
                if (p->dead_time > 8)
                    p->flags |= ACTOR_REMOVE;
            } else if (p->dead_time > 80) {
                p->state |= FIGHTER_NO_HIT | FIGHTER_BLINK | FIGHTER_FROZEN;
                p->dead_time = 0;
            }
        }
        if (p->life <= 0 && (p->on_screen == 0 || p->unseen_time > 60 || p->distance > 2000.0f))
            p->flags |= ACTOR_REMOVE;
    } else {
        enemy_draw(p);
    }

    SELECT_LAYER(world_layer);
    if (enemy_kinds[p->type].draw)
        enemy_kinds[p->type].draw(p);
}

void civilian_direction_choose(Enemy *p)
{
    Enemy *other;
    f32 distance;
    Vec way;

    if (p->grounded) {
        if ((p->index & 7) == ((game_tick + 4) & 7)) {
            p->ai_vector = vec_zero;
            VEC_SUB(way, p->goal, p->position);
            way.y = 0.0f;
            if (vec_normalize(&way, &way) > 80.0f) {
                p->ai_vector.x = way.x;
                p->ai_vector.y = way.y;
                p->ai_vector.z = way.z;
            }

            for (other = civilian_list; other; other = other->older) {
                if (p != other) {
                    distance = enemy_distances[p->index][other->index];
                    if (other->state & FIGHTER_DEAD) {
                        if (distance < 200.0f * 200.0f) {
                            p->fear += 50;
                            p->angry += 20;
                        }
                        if (distance < 120.0f * 120.0f) {
                            if (MOTION_FLAGS(p) & (MF_LOCKED | MF_LOW)) {
                                p->angry += 20;
                            } else {
                                p->fear += 50;
                                p->angry += 10;
                                way = other->center;
                                VEC_ADD(way, way, player_position);
                                VEC_DIVIDE(way, 2.0f);
                                VEC_SUB(way, way, other->center);
                                way.y = 0.0f;
                                way = vec_unit(&way);
                                STEER(p, way, 0.1);
                            }
                        }
                    }
                    if (distance < 60.0f * 60.0f) {
                        p->fear += 5;
                        VEC_SUB(way, p->center, other->center);
                        way.y = 0.0f;
                        way = vec_unit(&way);
                        STEER(p, way, 0.4);
                    }
                }
            }

            for (other = enemy_list; other; other = other->older) {
                distance = enemy_distances[p->index][other->index];
                if (other->state & FIGHTER_DEAD) {
                    if (distance < 150.0f * 150.0f) {
                        p->fear += 30;
                        p->angry += 15;
                    }
                    if (distance < 70.0f * 70.0f) {
                        if (MOTION_FLAGS(p) & (MF_LOCKED | MF_LOW)) {
                            p->angry += 15;
                        } else {
                            p->fear += 30;
                            p->angry += 15;
                            way = other->center;
                            VEC_ADD(way, way, player_position);
                            VEC_DIVIDE(way, 2.0f);
                            VEC_SUB(way, way, p->center);
                            way.y = 0.0f;
                            way = vec_unit(&way);
                            STEER(p, way, -0.05);
                        }
                    }
                }
                if (distance < 40.0f * 40.0f) {
                    if (!(MOTION_FLAGS(p) & (MF_LOCKED | MF_LOW))) {
                        p->fear += 30;
                        VEC_SUB(way, p->center, other->center);
                        way.y = 0.0f;
                        way = vec_unit(&way);
                        STEER(p, way, 0.1);
                    }
                }
                if (distance < 20.0f * 20.0f) {
                    p->fear += 50;
                    VEC_SUB(way, p->center, other->center);
                    way.y = 0.0f;
                    way = vec_unit(&way);
                    STEER(p, way, 0.3);
                }
            }

            if (p->distance < 60.0f) {
                VEC_SUB(way, p->center, player_position);
                way.y = 0.0f;
                way = vec_unit(&way);
                if (p->distance < 40.0f)
                    STEER(p, way, 0.3);
                else
                    STEER(p, way, 0.15);
            }
            ai_avoid_walls(p);
        }
    }
}

s32 civilian_hands_free(Enemy *p)
{
    if (p->type == PERSON_3 || p->type == PERSON_4 || p->type == PERSON_5)
        return 0;
    return 1;
}

static __inline__ void civilian_motion_start(Enemy *p, s32 motion, s32 carry_motion)
{
    if (civilian_hands_free(p))
        motion_start(p, motion);
    else
        motion_start(p, carry_motion);
}

void civilian_flee_run(Enemy *p)
{
    Vec place;

    if (!(MOTION_FLAGS(p) & MF_HIT)) {
        if ((s16)p->fear < (s16)p->angry + 300 && boss_list == 0) {
            place = camera.aim;
            VEC_SUB(place, place, player_position);
            VEC_ADD(place, place, camera.aim);
            p->goal = place;
        } else {
            VEC_MUL(place, p->position, 2.0f);
            VEC_SUB(place, place, camera.aim);
            p->goal = place;
        }
    }
    civilian_direction_choose(p);
    if (p->end_pose > 0)
        return;

    if (vec_length_squared(&p->ai_vector) > 0.01) {
        civilian_motion_start(p, MOTION_CIVILIAN_RUN, MOTION_CIVILIAN_CARRY_RUN);
    } else if ((s16)p->fear == 0) {
        civilian_motion_start(p, MOTION_CIVILIAN_CALM, MOTION_CIVILIAN_CARRY_CALM);
    } else if ((s16)p->fear > 300) {
        if ((s16)p->angry < 300)
            civilian_motion_start(p, MOTION_CIVILIAN_COWER, MOTION_CIVILIAN_CARRY_COWER);
        else
            civilian_motion_start(p, MOTION_CIVILIAN_ANGRY, MOTION_CIVILIAN_CARRY_ANGRY);
    } else {
        civilian_motion_start(p, MOTION_CIVILIAN_DUCK, MOTION_CIVILIAN_CARRY_DUCK);
    }
}

void civilian_walk_run(Enemy *p)
{
    if (p->end_pose <= 0) {
        switch (p->motion) {
        case MOTION_NONE:
            break;
        case MOTION_STAND:
            motion_start(p, MOTION_CIVILIAN_STAND);
            break;
        default:
            if (random_range(0, 100) > 80) {
                if (p->motion == MOTION_CIVILIAN_STAND) {
                    motion_start(p, MOTION_CIVILIAN_WALK);
                    p->ai_vector.x = random_range(-10, 10) / 40.0;
                    p->ai_vector.z = random_range(-10, 10) / 40.0;
                    ai_avoid_walls(p);
                } else {
                    motion_start(p, MOTION_CIVILIAN_STAND);
                }
            } else {
                motion_start(p, p->motion);
            }
            break;
        }
    }
}

void civilian_held_run(Enemy *p)
{
    p->ai_vector = vec_zero;
    if (p->end_pose <= 0 || (MOTION_FLAGS(p) & MF_FREE))
        motion_start(p, MOTION_CIVILIAN_HELD);
}

void civilian_released_run(Enemy *p)
{
    if (p->grounded) {
        p->modes[0] = p->modes[1];
        p->modes[1] = p->modes[2];
        motion_start(p, MOTION_GET_UP);
    }
}

void civilian_afraid_run(Enemy *p)
{
    f32 best = 100000000.0f;
    Enemy *nearest = 0;
    Enemy *enemy;
    f32 distance;

    for (enemy = enemy_list; enemy; enemy = enemy->older) {
        distance = vec_distance_squared(&enemy->position, &p->position);
        if (best > distance) {
            best = distance;
            nearest = enemy;
        }
    }

    if (best < 140.0f * 140.0f && nearest) {
        p->aim = nearest->center;
        if (p->end_pose <= 0) {
            p->motion_stretch = random_range(7, 16) / 10.0;
            if (random_range(0, 10) < 3) {
                p->ai_vector = vec_zero;
                motion_start(p, MOTION_CIVILIAN_AFRAID_STILL);
            } else {
                Vec way = p->center;

                VEC_SUB(way, way, nearest->center);
                p->ai_vector = vec_unit(&way);
                VEC_SCALE(p->ai_vector, 0.5);
                motion_start(p, MOTION_CIVILIAN_AFRAID_BACK);
            }
        }
    } else {
        p->ai_vector = vec_zero;
        if (p->end_pose <= 0) {
            if (p->motion == MOTION_CIVILIAN_WATCH) {
                switch (random_range(0, 128) % 2) {
                case 0:
                    motion_start(p, MOTION_CIVILIAN_WATCH_MOVE_1);
                    break;
                case 1:
                    motion_start(p, MOTION_CIVILIAN_WATCH_MOVE_2);
                    break;
                }
            } else {
                motion_start(p, MOTION_CIVILIAN_WATCH);
            }
        }
        if (nearest)
            p->aim = nearest->center;
    }
}

void civilian_stay_run(Enemy *p)
{
    s32 chance;

    p->ai_vector = vec_zero;
    if (p->frame_time <= 0.0f) {
        chance = random_range(0, 100);
        p->motion_stretch = random_range(80, 140) / 100.0;
        if (chance < 30)
            motion_start(p, MOTION_CIVILIAN_STAY_1);
        else if (chance < 60)
            motion_start(p, MOTION_CIVILIAN_STAY_2);
        else
            motion_start(p, MOTION_CIVILIAN_STAY_3);
    }
}

void civilian_vehicle_run(Enemy *p)
{
    if (p->frame_time <= 0.0f) {
        if ((s16)p->fear > 60 && (s16)p->angry < 800) {
            p->motion_stretch = random_range(50, 200) / 100.0;
            motion_start(p, MOTION_CIVILIAN_COWER);
        } else {
            if (random_range(0, 100) < 70)
                motion_start(p, MOTION_CIVILIAN_CALM);
            else
                motion_start(p, MOTION_CIVILIAN_DUCK);
            p->spin.y = random_range(-50, 50) / 600.0;
        }
    }

    if (p->parent && p->parent->kind == ACTOR_VEHICLE) {
        mat_push_unit();
        translate(&((Vehicle *)p->parent)->position);
        mat_multiply(&((Vehicle *)p->parent)->matrix);
        VEC_SUB(p->home, p->home, p->ground_velocity);
        mat_apply(p->home, &p->goal);
        mat_pop();
    }

    {
        Vec way;
        f32 speed;

        VEC_SUB(way, p->goal, p->position);
        way.y = 0.0f;
        speed = vec_normalize(&way, &way) / 32.0f;
        p->ai_vector.x = speed * way.x;
        p->ai_vector.y = speed * way.y;
        p->ai_vector.z = speed * way.z;
    }
    ai_avoid_edges(p);
}

void civilian_update(Enemy *p)
{
    p->old_center = p->center;
    enemy_move(p);
    enemy_ground_update(p);
    VEC_ADD(p->goal, p->goal, p->ground_velocity);
    VEC_ADD(p->home, p->home, p->ground_velocity);
    motion_run(p);
    enemy_move_draw(p);
    if (MOTION_FLAGS(p) & MF_LOW)
        VEC_SCALE(p->ai_vector, 0.5);
    if (MOTION_FLAGS(p) & (MF_AIM | MF_FREE | MF_RECOIL))
        VEC_SCALE(p->ai_vector, 0.97);

    if (!(p->state & FIGHTER_DEAD)) {
        switch (p->modes[0]) {
        case CIVILIAN_FLEE:
            civilian_flee_run(p);
            break;
        case CIVILIAN_HELD:
            civilian_held_run(p);
            break;
        case CIVILIAN_FREED:
            civilian_released_run(p);
            break;
        case CIVILIAN_FEAR_ENEMY:
            civilian_afraid_run(p);
            break;
        case CIVILIAN_RIDE:
            civilian_vehicle_run(p);
            break;
        case CIVILIAN_STAY:
            civilian_stay_run(p);
            break;
        default:
            civilian_walk_run(p);
            break;
        }
    }

    if ((s16)p->fear > 0) {
        p->fear = (s16)p->fear * 0.98;
        if ((s16)p->fear <= 0)
            p->fear = 1;
    }
    if ((s16)p->angry > 0) {
        p->angry = (s16)p->angry * 0.98;
        if ((s16)p->angry <= 0)
            p->angry = 1;
    }
    VEC_ADD(p->goal, p->goal, p->ground_velocity);
}

s32 civilian_create_id(f32 x, f32 y, f32 z, s32 angle_x, s32 angle_y, s32 angle_z, Vehicle *parent, s32 type)
{
    Enemy *p;

    p = task_create_before(sizeof(Enemy), civilian_run, civilian_task_place);
    if (p) {
        p->kind = ACTOR_CIVILIAN;
        p->id = actor_new_id();
        p->flags = 0;
        p->draw = enemy_part_draw;
        p->update = civilian_update;
        p->type = type;
        p->position.x = x;
        p->position.y = y;
        p->position.z = z;
        p->rotation.x = 0;
        p->rotation.y = angle_y;
        p->rotation.z = 0;
        enemy_init(p, parent);
        civilian_list_add(p);
        enemy_distances_update(p);
        civilian_count_all++;
        civilian_count_solid++;
        civilian_count_alive++;
        return p->id;
    }
    return 0;
}
