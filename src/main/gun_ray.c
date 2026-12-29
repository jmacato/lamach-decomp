#include "translate.h"
#include "fast_sqrt.h"
#include "enemy.h"
#include "boss.h"
#include "shot.h"
#include "prop.h"
#include "ai.h"
#include "civilian.h"
#include "ground.h"
#include "player.h"
#include "ride.h"
#include "sound.h"
#include "vector.h"

#define HAS_PART(enemy, part) ((enemy)->parts_left & 1 << (part))

enum { HIT_FROM_FRONT, HIT_FROM_RIGHT, HIT_FROM_BACK, HIT_FROM_LEFT };

#define VEC_INC_HALF(out, a) ((out).x += (a).x * 0.5, (out).y += (a).y * 0.5, (out).z += (a).z * 0.5)
#define VEC_MOMENT(out, force, arm) \
    ((out).x = -(force).z * (arm).y + (force).y * (arm).z, \
     (out).y = -(force).x * (arm).z + (force).z * (arm).x, \
     (out).z = -(force).y * (arm).x + (force).x * (arm).y)

/* Keep the nearest hit of a list. */
#define NEAREST(actor, list, test, hit, found) \
    for (actor = list; actor; actor = actor->older) { \
        distance = test; \
        if (distance >= 0.0f && distance < best) { \
            best = distance; \
            hit = found; \
        } \
    }

/* The same, without the actor that asks. */
#define NEAREST_OTHER(actor, list, test) \
    for (actor = list; actor; actor = actor->older) { \
        if (actor->id != id) { \
            distance = test; \
            if (distance >= 0.0f && distance < best) \
                best = distance; \
        } \
    }

extern Vec boss_hit_normal;
extern void hit_effect_metal_create();
extern void armor_hit_create();
extern void armor_hit_create_colored();

static __inline__ f32 enter_sphere(Vec *start, Vec *direction, Vec *center, f32 radius)
{
    f32 x, y, z, a, b, c, square, root;

    x = start->x - center->x;
    y = start->y - center->y;
    z = start->z - center->z;
    a = VEC_DOT(*direction, *direction);
    if (a < 0.0001)
        return -ray_miss;
    b = x * direction->x + y * direction->y + z * direction->z;
    c = x * x + y * y + z * z - radius;
    if (b > 0.0f && c > 0.0f)
        return -ray_miss;
    square = b * b - a * c;
    if (square < 0.0f)
        return -ray_miss;
    root = FAST_SQRT(square);
    return (-b - root) / a;
}

f32 ray_sphere_enter(Vec *start, Vec *direction, Vec *center, f32 radius)
{
    f32 a, b, c, root;
    f32 x, y, z;

    a = VEC_DOT(*direction, *direction);
    if (a < 0.0001)
        return -ray_miss;
    x = start->x - center->x;
    y = start->y - center->y;
    z = start->z - center->z;
    b = x * direction->x + y * direction->y + z * direction->z;
    c = x * x + y * y + z * z - radius;
    if (b > 0.0f && c > 0.0f)
        return -ray_miss;
    root = b * b - a * c;
    if (root < 0.0f)
        return -ray_miss;
    root = FAST_SQRT(root);
    return (-b - root) / a;
}

f32 ray_sphere_test(const Vec *start, const Vec *direction, const Vec *center, f32 radius)
{
    f32 x, y, z, a, b, c;

    x = start->x - center->x;
    y = start->y - center->y;
    z = start->z - center->z;
    a = VEC_DOT(*direction, *direction);
    if (a < 0.0001)
        return -ray_miss;
    b = x * direction->x + y * direction->y + z * direction->z;
    c = x * x + y * y + z * z - radius;
    if (b > 0.0f && c > 0.0f)
        return -ray_miss;
    return b * b - a * c;
}

#define TEST_FIRST_PART(index) \
    part = &enemy->parts[index]; \
    distance = enter_sphere(start, &direction, &part->pos, joints[index].radius); \
    if (distance >= 0.0f && distance <= 1.5f) { \
        found = part; \
        best = distance; \
    }

#define TEST_POINT(position, radius) \
    distance = enter_sphere(start, &direction, position, radius); \
    if (distance >= 0.0f && distance <= 1.5f && distance < best) { \
        found = part; \
        best = distance; \
    }

#define TEST_PART(index) \
    part = &enemy->parts[index]; \
    TEST_POINT(&part->pos, joints[index].radius)

f32 ray_hit_enemy(Vec *start, Vec *end, Enemy *enemy, Part **hit)
{
    Vec direction;
    f32 best, distance;
    Part *part, *found;
    const Joint *joints;

    if (enemy->visible == 0 || enemy->safe_time > 0)
        return -1.0f;
    if (enemy->state & FIGHTER_NO_HIT)
        return -1.0f;
    if (enemy->kind == ACTOR_CIVILIAN && enemy->distance < 20.0f)
        return -1.0f;
    if (enemy->flags & (ACTOR_ASLEEP | ACTOR_REMOVE))
        return -1.0f;

    best = ray_miss;
    found = 0;
    direction = *end;
    VEC_DEC(direction, enemy->velocity);
    part = &enemy->parts[PART_WAIST];
    distance = enter_sphere(start, end, &part->pos, 225.0f);
    if (distance < -1.5f || distance > 1.5f)
        return -1.0f;
    joints = body_joints[enemy_kinds[part->owner->type].body];

    if (HAS_PART(enemy, PART_WAIST)) {
        TEST_FIRST_PART(PART_WAIST)
        if (HAS_PART(enemy, PART_CHEST)) {
            TEST_PART(PART_CHEST)
            if (HAS_PART(enemy, PART_NECK)) {
                TEST_PART(PART_NECK)
                if (HAS_PART(enemy, PART_HEAD)) {
                    TEST_PART(PART_HEAD)
                }
            }
            if (HAS_PART(enemy, PART_RIGHT_ARM)) {
                TEST_PART(PART_RIGHT_ARM)
                if (HAS_PART(enemy, PART_RIGHT_FOREARM)) {
                    TEST_PART(PART_RIGHT_FOREARM)
                    if (HAS_PART(enemy, PART_RIGHT_HAND)) {
                        TEST_PART(PART_RIGHT_HAND)
                        if (part->weapon == 0) {
                            TEST_POINT(&part->weapon_place, 10.0f)
                        }
                    }
                }
            }
            if (HAS_PART(enemy, PART_LEFT_ARM)) {
                TEST_PART(PART_LEFT_ARM)
                if (HAS_PART(enemy, PART_LEFT_FOREARM)) {
                    TEST_PART(PART_LEFT_FOREARM)
                    if (HAS_PART(enemy, PART_LEFT_HAND)) {
                        TEST_PART(PART_LEFT_HAND)
                        if (part->weapon == 0) {
                            TEST_POINT(&part->weapon_place, 10.0f)
                        }
                    }
                }
            }
        }
        if (HAS_PART(enemy, PART_RIGHT_THIGH)) {
            TEST_PART(PART_RIGHT_THIGH)
            TEST_POINT(&enemy->right_knee, joints[PART_RIGHT_THIGH].radius)
            if (HAS_PART(enemy, PART_RIGHT_SHIN)) {
                TEST_PART(PART_RIGHT_SHIN)
                if (HAS_PART(enemy, PART_RIGHT_FOOT)) {
                    TEST_PART(PART_RIGHT_FOOT)
                }
            }
        }
        if (HAS_PART(enemy, PART_RIGHT_THIGH)) {
            TEST_PART(PART_LEFT_THIGH)
            TEST_POINT(&enemy->left_knee, joints[PART_LEFT_THIGH].radius)
            if (HAS_PART(enemy, PART_RIGHT_SHIN)) {
                TEST_PART(PART_LEFT_SHIN)
                if (HAS_PART(enemy, PART_RIGHT_FOOT)) {
                    TEST_PART(PART_LEFT_FOOT)
                }
            }
        }
    }

    if (found) {
        *hit = found;
        return best;
    }
    return -1.0f;
}

f32 ray_hit_prop(Vec *start, Vec *end, Prop *prop)
{
    Vec direction;
    f32 best, distance;

    if ((prop->state & PROP_NO_HIT) || (prop->flags & (PROP_HIDDEN | PROP_REMOVE)))
        return -1.0f;
    direction = *end;
    VEC_DEC(direction, prop->velocity);
    best = enter_sphere(start, &direction, &prop->position, prop_kinds[prop->type].size);
    if (prop->radius >= 0.0f) {
        best = ray_miss;
        distance = enter_sphere(start, &direction, &prop->center, prop->radius);
        if (distance >= 0.0f && distance < 1.5)
            best = distance;
        if (prop->radius2 >= 0.0f) {
            distance = enter_sphere(start, &direction, &prop->center2, prop->radius2);
            if (distance >= 0.0f && distance < 1.5 && distance < best)
                best = distance;
        }
    }
    if (best < 0.0f || best > 1.5f)
        return -1.0f;
    return best;
}

f32 ray_hit_shot(Vec *start, Vec *end, Shot *shot)
{
    Vec direction, center;
    f32 radius, distance;

    center = shot->position;
    VEC_INC(center, shot->drift);
    VEC_SUB(direction, *end, shot->velocity);
    VEC_DEC(direction, shot->drift);
    radius = shot->radius;
    if (active_player_count > 1)
        radius *= 0.75;
    radius *= (shot->distance + 240.0f) / 210.0f;
    distance = enter_sphere(start, &direction, &center, radius);
    if (distance >= 0.0f && distance < 2.5)
        return distance;
    center = shot->position;
    VEC_INC(center, shot->velocity);
    VEC_INC(center, shot->drift);
    VEC_INC(direction, shot->drift);
    distance = enter_sphere(start, &direction, &center, radius);
    if (distance >= 0.0f && distance < 2.5)
        return distance;
    return -1.0f;
}

f32 ray_hit_boss(Vec *start, Vec *end, Boss *boss, BossPart **hit)
{
    Vec unused, direction, normal, best_normal;
    f32 distance, best;
    BossPart *found;
    u32 i;

    direction = *end;
    VEC_DEC(direction, boss->velocity);
    if (boss->state & BOSS_NO_HIT)
        return -1.0f;
    if (boss->flags & (BOSS_PAUSED | BOSS_REMOVE))
        return -1.0f;
    distance = enter_sphere(start, &direction, &boss->center, boss->radius);
    if (distance > 1.0f)
        return -1.0f;

    best = ray_miss;
    found = 0;
    for (i = 0; i < boss->part_count; i++) {
        BossPart *part = &boss->parts[i];
        f32 near;

        if (part->radius <= 0.01)
            continue;
        near = enter_sphere(start, &direction, &part->place, part->radius);
        if (near < 1.0f && near < best) {
            if (boss_part_hit_line(start, &direction, part, &distance, &normal) && distance < best) {
                best = distance;
                found = part;
                best_normal = normal;
            }
        }
    }
    if (found) {
        *hit = found;
        boss_hit_normal = best_normal;
        return best;
    }
    return -1.0f;
}

f32 player_bullet_hit(Vec *start, Vec *direction, Vec *power, Vec *normal, s32 damage, s32 player,
    Actor **target)
{
    f32 best = ray_miss;
    f32 distance;
    f32 scale;
    f32 miss;
    Part *hit_part = 0;
    BossPart *hit_boss_part = 0;
    Prop *hit_prop = 0;
    Shot *hit_shot = 0;
    Shot *shot;
    Prop *prop;
    Boss *boss;
    Enemy *enemy;
    Vec point;
    Vec moment;
    Vec force;
    Vec arm;
    BossPart *boss_part;
    Part *part;

    NEAREST(shot, shot_list, ray_hit_shot(start, direction, shot), hit_shot, shot)
    NEAREST(prop, prop_list, ray_hit_prop(start, direction, prop), hit_prop, prop)
    NEAREST(boss, boss_list, ray_hit_boss(start, direction, boss, &boss_part), hit_boss_part, boss_part)
    NEAREST(enemy, enemy_list, ray_hit_enemy(start, direction, enemy, &part), hit_part, part)
    NEAREST(enemy, civilian_list, ray_hit_enemy(start, direction, enemy, &part), hit_part, part)
    miss = -1.0f;
    shot = hit_shot;
    prop = hit_prop;
    boss_part = hit_boss_part;
    part = hit_part;

    if (shot && !prop && !part && !boss_part) {
        shot->health -= damage;
        if (shot->health <= 0)
            shot->burst = 1;
        *normal = vec_zero;
        *target = 0;
        sound_play(SE_MISSILE_HIT);
        return best;
    }

    if (prop && !part && !boss_part) {
        Vec push;
        Vec turn;

        score_add_prop(player, prop);
        point = *start;
        VEC_INC_BY(point, *direction, best);
        *normal = vec_unit(direction);
        normal->x = -normal->x;
        normal->y = -normal->y;
        normal->z = -normal->z;

        scale = random_range(60, 150) / 800.0 / prop_kinds[prop->type].mass;
        VEC_MUL(push, *power, scale);
        push.y += 20.0f / (prop_kinds[prop->type].mass + 2.0f);

        VEC_SUB(arm, point, prop->position);
        VEC_MOMENT(moment, *power, arm);
        turn.x = moment.x / (prop_kinds[prop->type].inertia.x + 1.0f) / 16.0f;
        turn.y = moment.y / (prop_kinds[prop->type].inertia.y + 1.0f) / 16.0f;
        turn.z = moment.z / (prop_kinds[prop->type].inertia.z + 1.0f) / 16.0f;

        VEC_INC(prop->velocity, push);
        VEC_INC(prop->spin, turn);
        if (prop->parent && prop->parent->kind == ACTOR_ENEMY) {
            VEC_INC_HALF(prop->parent->velocity, push);
            VEC_INC_HALF(prop->parent->spin, turn);
        }
        prop->life -= damage;
        prop->player = player;
        *target = (Actor *)prop;
        sound_play(SE_PROP_HIT);
        return best;
    }

    if (boss_part && !part) {
        s32 angle;
        s32 side;
        s32 sound;

        ride_set_target(boss_part->owner->id);
        point = *start;
        VEC_INC_BY(point, *direction, best);
        *normal = boss_hit_normal;

        angle = atan2_angle(-power->x, power->z) - boss_part->owner->rotation.y;
        angle &= 0xFFFF;
        if (angle > 0x2000 && angle < 0x6000)
            side = HIT_FROM_RIGHT;
        else if (angle > 0x6000 && angle < 0xA000)
            side = HIT_FROM_FRONT;
        else if (angle > 0xA000 && angle < 0xE000)
            side = HIT_FROM_LEFT;
        else
            side = HIT_FROM_BACK;
        boss_part->owner->side = side;
        boss_part->owner->hit_toggle ^= 1;
        boss_part->owner->player = player;
        if (boss_part->index < 32)
            boss_part->owner->hits |= 1 << boss_part->index;
        else
            boss_part->owner->hits_high |= 1 << (boss_part->index - 32);

        damage *= boss_part->factor;
        if (damage <= 0) {
            damage = 0;
            sound = SE_BOSS_HIT_ARMOR;
            hit_effect_metal_create(&point, direction, &boss_part->owner->velocity, normal, 4.0);
        } else if (damage > 3) {
            sound = SE_BOSS_HIT_HARD;
            armor_hit_create(&point, direction, &boss_part->owner->velocity, normal, 1.0);
        } else {
            sound = SE_BOSS_HIT;
            armor_hit_create_colored(&point, direction, &boss_part->owner->velocity, normal, 1.0);
        }

        if (active_player_count > 1)
            damage--;
        if (damage < 0)
            damage = 0;
        boss_part->last_life = boss_part->life;
        boss_part->life -= damage;
        boss_part->owner->life -= damage;
        score_boss_hit(boss_part->owner);
        boss_part_damage(boss_part);
        if (boss_part->owner->life <= 0)
            boss_defeat(boss_part->owner);

        *target = (Actor *)boss_part->owner;
        sound_play(sound);
        return best;
    }

    if (part) {
        if ((part->owner->life > 0 && part->owner->kind == ACTOR_ENEMY
             && (MOTION_FLAGS(part->owner) & MF_HIT))
            || part->owner->hit_time > 0) {
            ride_set_target(part->owner->id);
            part->owner->unseen_time = 0;
        }
        point = *start;
        VEC_INC_BY(point, *direction, best);

        scale = random_range(80, 130) / 100.0;
        if (part->owner->life > 0) {
            switch (part->type) {
            case PART_NECK:
            case PART_HEAD:
                scale /= 4.0f;
            }
        }
        if (part->owner->kind == ACTOR_CIVILIAN)
            scale /= 2.0f;
        VEC_MUL(force, *power, scale);
        VEC_INC(part->force, force);
        if (part->owner->life <= 0)
            VEC_SCALE(force, 0.7);

        VEC_SUB(arm, point, part->pos);
        VEC_MOMENT(moment, force, arm);
        VEC_INC(part->torque, moment);
        *normal = vec_unit(&arm);
        enemy_hit(part->owner, part, &force, damage + part->owner->extra_damage, player);
        *target = (Actor *)part->owner;
        return best;
    }
    return miss;
}

f32 ray_find_target(Vec *start, Vec *direction, Actor **target)
{
    Vec unused[2];
    Part *part;
    BossPart *boss_part;
    f32 best, distance;
    Part *hit_part;
    BossPart *hit_boss_part;
    Prop *hit_prop;
    Prop *prop;
    Boss *boss;
    Enemy *enemy;

    best = ray_miss;
    hit_part = 0;
    hit_boss_part = 0;
    hit_prop = 0;
    NEAREST(boss, boss_list, ray_hit_boss(start, direction, boss, &boss_part), hit_boss_part, boss_part)
    NEAREST(prop, prop_list, ray_hit_prop(start, direction, prop), hit_prop, prop)
    NEAREST(enemy, enemy_list, ray_hit_enemy(start, direction, enemy, &part), hit_part, part)
    NEAREST(enemy, civilian_list, ray_hit_enemy(start, direction, enemy, &part), hit_part, part)
    if (hit_part)
        *target = (Actor *)hit_part->owner;
    else if (hit_boss_part)
        *target = (Actor *)hit_boss_part->owner;
    else
        *target = (Actor *)hit_prop;
    if (best < ray_miss)
        return best;
    return -1.0f;
}

f32 ray_find_other(Vec *start, Vec *direction, s32 id)
{
    f32 best = ray_miss;
    f32 distance;
    Prop *prop;
    Boss *boss;
    Enemy *enemy;
    Vec unused[2];
    BossPart *boss_part;
    Part *part;

    NEAREST_OTHER(prop, prop_list, ray_hit_prop(start, direction, prop))
    NEAREST_OTHER(boss, boss_list, ray_hit_boss(start, direction, boss, &boss_part))
    NEAREST_OTHER(enemy, enemy_list, ray_hit_enemy(start, direction, enemy, &part))
    NEAREST_OTHER(enemy, civilian_list, ray_hit_enemy(start, direction, enemy, &part))
    if (best < ray_miss)
        return best;
    return -1.0f;
}
