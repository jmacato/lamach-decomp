#include "translate.h"
#include "enemy.h"
#include "ai.h"
#include "camera.h"
#include "civilian.h"
#include "effect.h"
#include "player.h"
#include "prop.h"
#include "sound.h"
#include "stage.h"
#include "vector.h"

/* The side of the enemy that a shot comes from. */
enum {
    HIT_FRONT,
    HIT_RIGHT,
    HIT_BACK,
    HIT_LEFT
};

enum {
    BREAK_TIME = 6,
    BURST_TIME = 12,
    HIT_TIME = 25
};

#define DEAD_POSE_TIME 120.0f

extern f32 enemy_hit_push;
extern f32 enemy_hit_push_alive;

void enemy_parts_drop(Part *part)
{
    Part *child;

    if (part->health > 0)
        part->health = 0;
    if (part->weapon >= 0)
        prop_create_from_part(part, part->owner, 0);
    for (child = part->child; child; child = child->next)
        enemy_parts_drop(child);
}

void enemy_die(Enemy *p)
{
    if (p->state & FIGHTER_DEAD) {
        p->motion = MOTION_NONE;
        p->frame_time = DEAD_POSE_TIME;
        p->end_pose = 1;
        return;
    }

    p->dead_time = 0;
    p->life = 0;
    p->state |= FIGHTER_DEAD;
    if (!(MOTION_FLAGS(p) & MF_SLIDE)) {
        p->motion = MOTION_NONE;
        p->frame_time = DEAD_POSE_TIME;
        p->end_pose = 1;
    }
    enemy_parts_drop(&p->parts[PART_WAIST]);
    if (p->kind == ACTOR_ENEMY) {
        if (p->parts[PART_HEAD].health > 0) {
            p->parts[PART_HEAD].health = 0;
            p->parts[PART_HEAD].state = PART_DESTROYED;
            enemy_part_models_set(&p->parts[PART_HEAD]);
            debris_create(0, 0, 3, &p->parts[PART_HEAD].pos, &vec_zero, &p->velocity, 1.0f);
        }
        if (p->parts[PART_CHEST].health > 0) {
            p->parts[PART_CHEST].health = 0;
            p->parts[PART_CHEST].state = PART_DESTROYED;
            enemy_part_models_set(&p->parts[PART_CHEST]);
            debris_create(0, 0, 3, &p->parts[PART_CHEST].pos, &vec_zero, &p->velocity, 1.0f);
        }
    }
}

void enemy_part_detach(Part *part)
{
    Part *child;

    if (part->weapon >= 0)
        prop_create_from_part(part, part->owner, 0);
    part->owner->parts_left &= ~part->mask;
    for (child = part->child; child; child = child->next)
        enemy_part_detach(child);
}

void enemy_part_cut(Part *part)
{
    if (part && part->owner->kind == ACTOR_ENEMY) {
        enemy_part_detach(part);
        debris_blow_off_enemy_part(part);
        part->child = 0;
    }
}

void enemy_parts_break_start(Part *part)
{
    Part *child;

    if (part) {
        if (part->health > 0) {
            part->mode = PART_BREAKING;
            part->timer = BREAK_TIME;
            part->owner->breaking = 1;
        }
        for (child = part->child; child; child = child->next)
            enemy_parts_break_start(child);
    }
}

void enemy_break_all(Enemy *p)
{
    if (p->kind == ACTOR_ENEMY)
        enemy_parts_break_start(&p->parts[PART_WAIST]);
}

void enemy_part_damage_check(Part *part)
{
    Enemy *p;

    if (part == 0)
        return;
    p = part->owner;
    if (part->health > 3)
        return;
    if (part->health > 0) {
        if (part->state)
            return;
        debris_create(0, 0, 3, &part->pos, &vec_zero, &part->speed, 1.5f);
        part->state = PART_DAMAGED;
        enemy_part_models_set(part);
        return;
    }

    if (p->life < 0 && part->health < -3 && part->type > PART_CHEST)
        return;
    if (part->state <= PART_DAMAGED) {
        part->mode = PART_BURSTING;
        part->timer = BURST_TIME;
        p->breaking = 1;
    }
    if (part->type == PART_CHEST) {
        if (part->owner->parts[PART_HEAD].state <= PART_DAMAGED) {
            part->owner->parts[PART_HEAD].mode = PART_BURSTING;
            part->owner->parts[PART_HEAD].timer = BURST_TIME;
            p->breaking = 1;
        }
        if (part->owner->parts[PART_NECK].state <= PART_DAMAGED) {
            part->owner->parts[PART_NECK].mode = PART_BURSTING;
            part->owner->parts[PART_NECK].timer = BURST_TIME;
            p->breaking = 1;
        }
    }
}

void enemy_part_damage_spread(Part *part, Enemy *p)
{
    if (part == 0 || p->kind != ACTOR_ENEMY)
        return;

    enemy_part_damage_check(part);
    if (part->child && part->child->health > 0) {
        if (--part->child->health <= 0)
            debris_create(0, 0, 2, &part->child->pos, &vec_zero, &part->child->speed, 1.0f);
        enemy_part_damage_check(part->child);
    }
    switch (part->type) {
    case PART_CHEST:
    case PART_RIGHT_FOREARM:
    case PART_RIGHT_HAND:
    case PART_LEFT_FOREARM:
    case PART_LEFT_HAND:
    case PART_RIGHT_SHIN:
    case PART_RIGHT_FOOT:
    case PART_LEFT_SHIN:
    case PART_LEFT_FOOT:
        if (--part->parent->health <= 0)
            debris_create(0, 0, 2, &part->parent->pos, &vec_zero, &part->parent->speed, 1.0f);
        enemy_part_damage_check(part->parent);
    }

    if (enemy_kinds[p->type].flags & KIND_DROPS_WEAPON) {
        if (part->type == PART_RIGHT_ARM || part->type == PART_RIGHT_FOREARM
            || part->type == PART_RIGHT_HAND) {
            if (p->parts[PART_RIGHT_HAND].weapon >= 0)
                prop_create_from_part(&p->parts[PART_RIGHT_HAND], p, 1);
        }
        if (part->type == PART_LEFT_ARM || part->type == PART_LEFT_FOREARM || part->type == PART_LEFT_HAND) {
            if (p->parts[PART_LEFT_HAND].weapon >= 0)
                prop_create_from_part(&p->parts[PART_LEFT_HAND], p, 1);
        }
    }
}

void enemy_parts_destroy(Part *part, Vec *speed)
{
    Part *child;

    if (part->owner->kind == ACTOR_ENEMY && part->state <= PART_DAMAGED) {
        part->health = 0;
        part->state = PART_DESTROYED;
        debris_create(0, 0, 2, &part->pos, &vec_zero, speed, 2.0f);
        enemy_part_models_set(part);
    }
    for (child = part->child; child; child = child->next)
        enemy_parts_destroy(child, speed);
}

void enemy_blast(Enemy *p, Vec *speed)
{
    enemy_parts_destroy(&p->parts[PART_WAIST], speed);
    if (p->life > 0) {
        if (MOTION_FLAGS(p) & MF_FLY)
            return;
        switch (random_range(0, 5)) {
        case 0:
            motion_start(p, MOTION_DUCK);
            break;
        case 1:
            motion_start(p, MOTION_BLAST_2);
            break;
        case 2:
            motion_start(p, MOTION_BLAST_3);
            break;
        case 3:
            motion_start(p, MOTION_BLAST_4);
            break;
        case 4:
            motion_start(p, MOTION_BLAST_5);
            break;
        default:
            motion_start(p, MOTION_BLAST_6);
            break;
        }
    } else {
        Vec ahead = { 0.0f, 0.0f, 1.0f };
        s32 motion;

        mat_push_unit();
        mat_rotate_y(p->rotation.y);
        mat_apply(ahead, &ahead);
        mat_pop();
        motion = vec_dot(speed, &ahead) > 0.0f ? MOTION_BLAST_DEAD_AHEAD : MOTION_BLAST_DEAD_BACK;
        p->motion = motion;
        motion_start(p, motion);
        p->velocity.x += speed->x;
        p->velocity.y += speed->y;
        p->velocity.z += speed->z;
    }
}

void enemy_hit(Enemy *p, Part *part, const Vec *way, s32 damage, s32 player)
{
    s32 power = damage;
    s32 sound = enemy_kinds[p->type].sound;
    s32 turn;
    s32 side;
    s32 type;
    s32 motion;
    f32 push;
    f32 angle;
    f32 weight;
    Enemy *other;

    if (part->health > 0 && part->health - damage <= 0)
        p->fear += 300;

    turn = (s16)atan2_angle(-way->x, way->z) - p->rotation.y;
    turn &= 0xFFFF;
    if (turn > 0x2000 && turn < 0x6000) {
        side = HIT_RIGHT;
    } else if (turn > 0x6000 && turn < 0xA000) {
        side = HIT_FRONT;
    } else if (turn > 0xA000 && turn < 0xE000) {
        side = HIT_LEFT;
    } else {
        side = HIT_BACK;
        damage++;
    }

    if (p->life > 0 && (part->type == PART_NECK || part->type == PART_HEAD)) {
        if ((MOTION_FLAGS(p) & MF_HIT) || p->hit_time)
            damage *= 2;
        else
            damage *= 10;
    }
    if (part->health > 0) {
        s32 rest;

        if (active_player_count > 1)
            damage--;
        rest = damage - part->health;
        part->health -= damage;
        if (rest <= 0)
            rest = 0;
        damage = rest;
    } else {
        part->health -= damage;
        p->ai_vector = vec_zero;
    }
    if (p->life <= 0)
        sound = SE_ENEMY_DEAD_HIT;
    p->last_player = player;
    if (p->kind == ACTOR_ENEMY)
        score_enemy_hit(player, p, part, power);
    enemy_part_damage_spread(part, p);

    if (p->life - damage <= 0) {
        p->spin.x *= 0.9;
        p->spin.z *= 0.9;
        p->parts[PART_WAIST].twist.x *= 0.9;
        p->parts[PART_WAIST].twist.z *= 0.9;
        p->velocity.x = (p->velocity.x + p->ground_velocity.x) / 2.0f;
        p->velocity.z = (p->velocity.z + p->ground_velocity.z) / 2.0f;
        angle = p->parts[PART_RIGHT_THIGH].angle.x;
        p->parts[PART_RIGHT_THIGH].twist.x -= angle / 32.0f;
        angle = p->parts[PART_LEFT_THIGH].angle.x;
        p->parts[PART_LEFT_THIGH].twist.x -= angle / 32.0f;
        if (p->motion == MOTION_NONE) {
            p->velocity.y += 0.27;
        } else {
            f32 lift = 60.0f / p->parts[PART_WAIST].mass;

            if (p->kind == ACTOR_CIVILIAN)
                p->velocity.y += 0.8;
            else if (MOTION_FLAGS(p) & MF_LOW)
                p->velocity.y += lift * 1.4;
            else
                p->velocity.y += lift * 1.2;
        }

        push = enemy_hit_push / (p->parts[PART_WAIST].mass + 10.0f);
        if (p->life > 0)
            push *= enemy_hit_push_alive;
        {
            Vec local;

            mat_push_unit();
            mat_rotate_y(TO_ANGLE(p->spin.y) * 4);
            mat_apply(*way, &local);
            p->velocity.x += push * local.x;
            p->velocity.z += push * local.z;
            p->parts[PART_WAIST].speed.x += push * local.x / 2.0f;
            p->parts[PART_WAIST].speed.z += push * local.z / 2.0f;
            mat_pop();
        }

        switch (part->type) {
        case PART_WAIST:
            p->stiff_time = 5;
            p->parts[PART_RIGHT_FOREARM].twist.z -= 0.05f;
            p->parts[PART_LEFT_FOREARM].twist.z += 0.05f;
            p->parts[PART_NECK].twist.x += 0.03f;
            break;
        case PART_CHEST:
            p->stiff_time = 6;
            p->parts[PART_RIGHT_ARM].twist.z -= 0.05f;
            p->parts[PART_LEFT_ARM].twist.z += 0.05f;
            break;
        case PART_NECK:
        case PART_HEAD:
            p->stiff_time = 4;
            break;
        case PART_RIGHT_ARM:
        case PART_RIGHT_FOREARM:
        case PART_RIGHT_HAND:
        case PART_LEFT_ARM:
        case PART_LEFT_FOREARM:
        case PART_LEFT_HAND:
            p->stiff_time = 7;
            p->parts[PART_HEAD].twist.x -= 0.1f;
            break;
        case PART_RIGHT_THIGH:
        case PART_RIGHT_SHIN:
        case PART_RIGHT_FOOT:
        case PART_LEFT_THIGH:
        case PART_LEFT_SHIN:
        case PART_LEFT_FOOT:
            p->stiff_time = 10;
            p->parts[PART_RIGHT_ARM].twist.z -= 0.05;
            p->parts[PART_LEFT_ARM].twist.z += 0.05;
            p->parts[PART_WAIST].twist.x += 0.01;
            p->parts[PART_CHEST].twist.x += 0.02;
            break;
        }
    } else {
        if (damage > 0) {
            weight = enemy_kinds[p->type].hit_weight;
            VEC_SCALE(p->spin, 0.66);
            p->velocity.x = (p->ground_velocity.x * 2.0f * weight + p->velocity.x) / (weight * 2.0f + 1.0f);
            p->velocity.z = (p->ground_velocity.z * 2.0f * weight + p->velocity.z) / (weight * 2.0f + 1.0f);
        }

        p->parts[PART_WAIST].torque.y += ((part->pos.x - p->parts[PART_WAIST].pos.x) * way->z
            - (part->pos.z - p->parts[PART_WAIST].pos.z) * way->x) / 4.0f;
        p->spin.y += (p->parts[PART_WAIST].torque.y / p->parts[PART_WAIST].inertia.y
            + p->parts[PART_CHEST].torque.y / p->parts[PART_WAIST].inertia.y / 2.0f)
            * enemy_kinds[p->type].hit_weight;
        {
            Vec local;

            mat_push_unit();
            if (MOTION_FLAGS(p) & MF_FLY)
                mat_rotate_y(TO_ANGLE(p->spin.y) / 2);
            else
                mat_rotate_y(TO_ANGLE(p->spin.y));
            mat_apply(*way, &local);
            if (damage > 0) {
                p->velocity.x += (local.x * 0.05 + (player_velocity.x - p->ground_velocity.x) * 0.35
                    + way->x * 0.05)
                    * enemy_kinds[p->type].hit_weight;
                p->velocity.z += (local.z * 0.05 + (player_velocity.z - p->ground_velocity.z) * 0.35
                    + way->z * 0.05)
                    * enemy_kinds[p->type].hit_weight;
            } else {
                p->velocity.x += (local.x * 0.07 + (player_velocity.x - p->ground_velocity.x) * 0.2
                    + way->x * 0.03)
                    * enemy_kinds[p->type].hit_weight;
                p->velocity.z += (local.z * 0.07 + (player_velocity.z - p->ground_velocity.z) * 0.2
                    + way->z * 0.03)
                    * enemy_kinds[p->type].hit_weight;
            }
            mat_pop();
        }
        p->velocity.y -= gravity;

        type = part->type;
        if (part->parent && (p->hit_count & 2))
            type = part->parent->type;
        if (p->life - damage > 0 && (part->type == PART_NECK || part->type == PART_HEAD))
            type = PART_CHEST;
        if (MOTION_FLAGS(p) & MF_LOW)
            motion = enemy_down_hit_motions[side][p->hit_count & 1][type];
        else
            motion = enemy_hit_motions[p->hit_motions][side][p->hit_count & 1][type];
        if (damage > 0)
            motion_start(p, motion);
        else
            motion_flinch(p, motion);
        p->hit_count++;
    }

    if (p->life > 0) {
        p->life -= damage;
        if (p->life <= 0) {
            p->life = 0;
            enemy_total_add(ENEMY_KILLED);
            sound = SE_ENEMY_KILL;
            if (p->kind == ACTOR_ENEMY && p->motion && !(MOTION_FLAGS(p) & MF_HIT)
                && p->hit_time <= 0) {
                if (part->type == PART_NECK || part->type == PART_HEAD) {
                    motion_start(p, enemy_hit_motions[p->hit_motions][HIT_FRONT][0][part->type]);
                    motion_blend(p);
                    sound = SE_HEAD_SHOT;
                    enemy_break_all(p);
                }
            }
            enemy_die(p);
            if (p->kind == ACTOR_CIVILIAN) {
                sound = enemy_kinds[p->type].sound;
                score_friend_hit(player, p, part);
                difficulty_raise_by_lives(1);
                for (other = civilian_list; other; other = other->older) {
                    other->fear += 500;
                    if (other->on_screen)
                        other->fear += 800;
                    other->aim = p->center;
                }
            } else {
                enemy_scare_all();
                for (other = civilian_list; other; other = other->older) {
                    other->fear += 200;
                    if (other->on_screen)
                        other->fear += 200;
                    other->aim = p->center;
                }
            }
        } else {
            if (p->kind == ACTOR_CIVILIAN) {
                sound = enemy_kinds[p->type].sound;
                score_friend_hit(player, p, part);
            }
            p->angry += 1200;
            p->fear = (s16)p->fear / 2;
        }
    } else {
        enemy_die(p);
        p->life -= damage;
        if (p->life >= 0)
            p->life = -1;
        p->frame_time = DEAD_POSE_TIME;
        if (p->dead_time > 6 && p->dead_time < 44) {
            if (active_player_count > 1)
                p->dead_time -= 3;
            else
                p->dead_time -= 5;
        }
    }
    p->hit_time = HIT_TIME;
    sound_play(sound);
}

void enemy_hit_push_random(void)
{
    enemy_hit_push = random_range(0, 8) / 5.0 + 4.0;
    enemy_hit_push_alive = random_range(4, 6) / 10.0;
}
