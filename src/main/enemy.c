#include "translate.h"
#include "enemy.h"
#include "prop.h"
#include "camera.h"
#include "task.h"
#include "message.h"
#include "game.h"
#include "ai.h"
#include "effect.h"
#include "ground.h"
#include "layer.h"
#include "mesh.h"
#include "player.h"
#include "render.h"
#include "stage.h"
#include "vector.h"
#include "matrix.h"

extern u32 enemy_first_living_id;
extern u32 enemy_first_id;
extern s32 enemy_count_all;
extern s32 enemy_count_solid;
extern s32 enemy_count_alive;
extern s32 enemies_created;
extern s32 enemies_removed;
extern s32 enemies_killed;
extern s32 weapon_best_priority;

extern void model_draw();

/* The bit of Part.weapon that says that the part has no weapon. */
#define NO_WEAPON 0x8000

void enemy_total_add(s32 event);
void enemy_weapon_choose(Enemy *p);
void enemy_part_models_set(Part *p);
s32 enemy_slot_take();
void enemy_part_init(Part *part, Enemy *p);

#define JOINT(p, part) body_joints[enemy_kinds[(p)->type].body][(part)->type]

/* Each model counts for the layer it goes to. A full layer passes the next models on. */
static __inline__ void count_normal_models(s32 count)
{
    enemy_models_drawn += count;
    enemy_models_left -= count;
    if (enemy_models_left < 0) {
        SELECT_LAYER(world_layer);
    }
}

static __inline__ void count_hit_models(s32 count)
{
    enemy_hit_models_drawn += count;
    enemy_hit_models_left -= count;
    if (enemy_hit_models_left < 0) {
        SELECT_LAYER(world_layer);
    }
}

static __inline__ void count_hit_models_spill(s32 count)
{
    enemy_hit_models_drawn += count;
    enemy_hit_models_left -= count;
    if (enemy_hit_models_left < 0) {
        SELECT_LAYER(enemy_layer_normal);
        enemy_models_left -= count;
        if (enemy_models_left < 0) {
            SELECT_LAYER(world_layer);
        }
    }
}

#define SHADOW_DRAW(p, models, part) \
    mat_multiply(&(p)->parts[part].matrix); \
    model_draw((models)[part])

void enemy_attack_flash_draw(Enemy *p)
{
    s32 frame;

    if (MOTION_FLAGS(p) & MF_AIM) {
        frame = p->time - p->length * 0.6;
        if (frame >= 0 && frame < enemy_eye_flash_count) {
            mat_push_unit();
            mat_load(&p->parts[PART_HEAD].matrix);
            mat_translate(0.0f, 1.5f, 2.5f);
            model_draw(attack_flash_models[frame]);
            mat_pop();
        }
    }
}

void enemy_shadow_draw(Enemy *p)
{
    s32 models;
    Matrix unused;

    if (p->ground && p->visible && p->ground != GROUND_WATER && enemy_kinds[p->type].shadow
        && !(p->altitude > 30.0f) && !(p->position.y > camera.position.y)) {
        switch (p->detail) {
        case ENEMY_NEAR:
            models = 8;
            break;
        case ENEMY_MIDDLE:
            models = 6;
            break;
        default:
            models = p->distance > 400.0f ? 1 : 3;
            break;
        }

        if (enemy_layer == ENEMY_LAYER_HIT)
            count_hit_models_spill(models);
        else if (enemy_layer == ENEMY_LAYER_NORMAL)
            count_normal_models(models);

        mat_push_empty();
        mat_load(&p->shadow_matrix);
        switch (p->detail) {
        case ENEMY_FAR:
            if (p->distance > 400.0f) {
                TRANSLATE(p->position);
                model_draw(enemy_kinds[p->type].shadow);
            } else {
                SHADOW_DRAW(p, enemy_shadow_models_far, PART_WAIST);
                mat_load(&p->shadow_matrix);
                SHADOW_DRAW(p, enemy_shadow_models_far, PART_RIGHT_THIGH);
                mat_load(&p->shadow_matrix);
                SHADOW_DRAW(p, enemy_shadow_models_far, PART_LEFT_THIGH);
            }
            break;
        case ENEMY_MIDDLE:
            SHADOW_DRAW(p, enemy_shadow_models, PART_WAIST);
            mat_load(&p->shadow_matrix);
            SHADOW_DRAW(p, enemy_shadow_models, PART_CHEST);
            mat_load(&p->shadow_matrix);
            SHADOW_DRAW(p, enemy_shadow_models, PART_RIGHT_THIGH);
            mat_load(&p->shadow_matrix);
            SHADOW_DRAW(p, enemy_shadow_models, PART_LEFT_THIGH);
            mat_load(&p->shadow_matrix);
            SHADOW_DRAW(p, enemy_shadow_models, PART_RIGHT_SHIN);
            mat_load(&p->shadow_matrix);
            SHADOW_DRAW(p, enemy_shadow_models, PART_LEFT_SHIN);
            break;
        default:
            SHADOW_DRAW(p, enemy_shadow_models, PART_WAIST);
            mat_load(&p->shadow_matrix);
            SHADOW_DRAW(p, enemy_shadow_models, PART_CHEST);
            mat_load(&p->shadow_matrix);
            SHADOW_DRAW(p, enemy_shadow_models, PART_RIGHT_ARM);
            mat_load(&p->shadow_matrix);
            SHADOW_DRAW(p, enemy_shadow_models, PART_LEFT_ARM);
            mat_load(&p->shadow_matrix);
            SHADOW_DRAW(p, enemy_shadow_models, PART_RIGHT_THIGH);
            mat_load(&p->shadow_matrix);
            SHADOW_DRAW(p, enemy_shadow_models, PART_LEFT_THIGH);
            mat_load(&p->shadow_matrix);
            SHADOW_DRAW(p, enemy_shadow_models, PART_RIGHT_SHIN);
            mat_load(&p->shadow_matrix);
            SHADOW_DRAW(p, enemy_shadow_models, PART_LEFT_SHIN);
            break;
        }
        mat_pop();
    }
}

void enemy_part_draw(Part *part)
{
    if (enemy_layer == ENEMY_LAYER_NORMAL)
        count_normal_models(1);
    else if (enemy_layer == ENEMY_LAYER_HIT)
        count_hit_models(1);

    mat_store(&part->matrix);
    if (part->timer > 0) {
        mat_push();
        mat_scale(1.4f, 1.1f, 1.4f);
        model_draw(part->models[part->owner->detail]);
        mat_pop();
    } else {
        model_draw(part->models[part->owner->detail]);
    }
}

void enemy_parts_draw(Part *part)
{
    const Joint *joint;

    mat_push();
    joint = &JOINT(part->owner, part);
    translate(&joint->place);
    mat_rotate_zyx_radians(&part->angle);
    if (part->type == PART_HEAD)
        part->owner->head_matrix = *mat_current();

    if (part->owner->visible) {
        part->owner->draw(part);
        if (part->weapon >= 0 && part->held >= 0) {
            mat_push();
            if (enemy_layer == ENEMY_LAYER_HIT)
                count_hit_models(1);
            if (enemy_layer == ENEMY_LAYER_NORMAL)
                count_normal_models(1);
            translate(&weapon_models[part->weapon].place);
            model_draw(part->weapon_model);
            mat_pop();
        }
    }

    joint = &JOINT(part->owner, part);
    translate_back(&joint->offset);
    for (part = part->child; part; part = part->next)
        enemy_parts_draw(part);
    mat_pop();
}

static __inline__ void enemy_visible_set(Enemy *p)
{
    if (p->state & FIGHTER_INVISIBLE) {
        p->ground = GROUND_NONE;
        p->visible = 0;
    }
    if (p->state & FIGHTER_BLINK) {
        enemy_blink_phase ^= 1;
        if (frame_parity == enemy_blink_phase)
            p->visible = 0;
        SELECT_LAYER(world_layer);
        p->ground = GROUND_NONE;
        enemy_layer = ENEMY_LAYER_NONE;
    }
}

void enemy_draw(Enemy *p)
{
    Matrix unused;

    enemy_visible_set(p);
    mat_push_unit();
    translate(&p->center);
    mat_rotate_yxz(&p->rotation);
    enemy_parts_draw(p->parts);
    mat_pop();
    enemy_shadow_draw(p);
}

void enemy_parts_move(Part *part)
{
    Matrix *matrix;
    const Joint *joint;
    Vec position;

    mat_push();
    matrix = mat_current();
    joint = &JOINT(part->owner, part);
    translate(&joint->place);
    switch (part->type) {
    case PART_RIGHT_SHIN:
        part->owner->right_knee.x = matrix->pos.x;
        part->owner->right_knee.y = matrix->pos.y;
        part->owner->right_knee.z = matrix->pos.z;
        break;
    case PART_LEFT_SHIN:
        part->owner->left_knee.x = matrix->pos.x;
        part->owner->left_knee.y = matrix->pos.y;
        part->owner->left_knee.z = matrix->pos.z;
        break;
    }
    mat_rotate_zyx_radians(&part->angle);
    if (part->type == PART_HEAD)
        part->owner->head_matrix = *matrix;
    if (part->owner->visible)
        part->owner->draw(part);

    if (part->weapon >= 0) {
        mat_push();
        translate(&weapon_models[part->weapon].place);
        mat_apply(vec_zero, &part->weapon_place);
        if (part->held >= 0) {
            if (enemy_layer == ENEMY_LAYER_HIT)
                count_hit_models_spill(1);
            if (enemy_layer == ENEMY_LAYER_NORMAL)
                count_normal_models(1);
            model_draw(part->weapon_model);
        } else {
            message_send(-part->held, MESSAGE_PUT_BODY, sizeof(Vec))->vec = part->weapon_place;
            message_send(-part->held, MESSAGE_SET_VELOCITY, sizeof(Vec))->vec = part->speed;
        }
        mat_pop();
        mat_apply(weapon_models[part->weapon].offset, &part->muzzle);
    }

    joint = &JOINT(part->owner, part);
    translate_back(&joint->offset);
    position.x = matrix->pos.x;
    position.y = matrix->pos.y;
    position.z = matrix->pos.z;
    VEC_SUB(part->speed, position, part->pos);
    VEC_INC(part->speed, part->owner->velocity);
    VEC_SCALE(part->speed, 0.5);
    part->pos = position;
    for (part = part->child; part; part = part->next)
        enemy_parts_move(part);
    mat_pop();
}

void enemy_move_draw(Enemy *p)
{
    Matrix unused;

    enemy_visible_set(p);
    mat_push_unit();
    translate(&p->center);
    mat_rotate_yxz(&p->rotation);
    enemy_parts_move(p->parts);
    mat_pop();
    enemy_shadow_draw(p);
}

static __inline__ void part_destroy(Part *part)
{
    part->state = PART_DESTROYED;
    part->health = 0;
}

s32 enemy_parts_break_run(Part *part)
{
    s32 count = 0;
    s32 i, k;
    Part *child;

    switch (part->mode) {
    case PART_BREAKING:
        if (--part->timer <= 0) {
            if (part->state <= PART_DAMAGED) {
                part_destroy(part);
                debris_create(0, 0, 2, &part->pos, &vec_zero, &vec_zero, 5.0f);
                enemy_part_models_set(part);
            }
            part->mode = PART_STEADY;
        } else {
            count = 1;
        }
        break;
    case PART_BURSTING:
        if (--part->timer <= 0) {
            debris_create(0, 0, 6, &part->pos, &vec_zero, &part->speed, 5.0f);
            for (i = 0; i <= 3; i++) {
                Vec place;

                place = part->pos;
                for (k = 0; k < (s32)part->pos.x % 3 + 1; k++)
                    ((f32 *)&place)[k] += ((s32)part->pos.z % 9 + 1) * part->speed.x * 0.15;
                flipbook_create(&place, &part->speed, &vec_zero, FLIPBOOK_DEBRIS_BLAST,
                    (f32)((s32)part->pos.x % 7 + 3) * 2.0 * 0.1);
            }
            part_destroy(part);
            enemy_part_models_set(part);
            part->mode = PART_STEADY;
        } else {
            count = 1;
        }
        break;
    }

    for (child = part->child; child; child = child->next)
        count += enemy_parts_break_run(child);
    return count;
}

void enemy_parts_place(Part *part)
{
    Matrix *matrix;
    const Joint *joint;
    Vec position;

    mat_push();
    matrix = mat_current();
    joint = &JOINT(part->owner, part);
    translate(&joint->place);
    if (part->type == PART_RIGHT_SHIN) {
        part->owner->right_knee.x = matrix->pos.x;
        part->owner->right_knee.y = matrix->pos.y;
        part->owner->right_knee.z = matrix->pos.z;
    } else if (part->type == PART_LEFT_SHIN) {
        part->owner->left_knee.x = matrix->pos.x;
        part->owner->left_knee.y = matrix->pos.y;
        part->owner->left_knee.z = matrix->pos.z;
    }
    mat_rotate_zyx_radians(&part->angle);

    joint = &JOINT(part->owner, part);
    translate_back(&joint->offset);
    position.x = matrix->pos.x;
    position.y = matrix->pos.y;
    position.z = matrix->pos.z;
    part->speed = vec_zero;
    part->pos = position;
    part->muzzle = position;
    part->weapon_place = position;
    mat_store(&part->matrix);
    for (part = part->child; part; part = part->next)
        enemy_parts_place(part);
    mat_pop();
}

void enemy_place(Enemy *p)
{
    Matrix unused;

    mat_push_empty();
    mat_load(mat_make_translation(p->center.x, p->center.y, p->center.z));
    mat_rotate_yxz(&p->rotation);
    mat_store(&p->head_matrix);
    enemy_parts_place(p->parts);
    mat_pop();
}

void enemy_list_init(void)
{
    s32 i;

    enemy_list = 0;
    for (i = 0; i < ENEMY_SLOTS; i++)
        enemy_slots[i] = 0;
}

void enemy_list_add(Enemy *p)
{
    if (enemy_list == 0) {
        p->newer = p->older = 0;
        enemy_list = p;
    } else {
        p->older = enemy_list;
        enemy_list->newer = p;
        p->newer = 0;
        enemy_list = p;
    }
    p->index = enemy_slot_take(p);
    enemy_total_add(ENEMY_CREATED);
}

void enemy_list_remove(Enemy *p)
{
    if (p) {
        message_send(p->id | MESSAGE_FOR_CHILDREN, MESSAGE_DELETE, 0);
        if (enemy_list == p) {
            enemy_list = p->older;
            if (p->older)
                p->older->newer = 0;
        } else if (p->newer) {
            p->newer->older = p->older;
            if (p->older)
                p->older->newer = p->newer;
        } else if (p->older) {
            p->older->newer = 0;
            enemy_list = p->older;
        } else {
            enemy_list = 0;
        }
        enemy_slots[p->index] = 0;
        enemy_total_add(ENEMY_REMOVED);
    }
}

Enemy *enemy_find(s32 id)
{
    Enemy *p;

    for (p = enemy_list; p; p = p->older) {
        if (!(p->flags & ACTOR_REMOVE) && p->id == id)
            return p;
    }
    return 0;
}

s32 enemy_status(s32 id)
{
    Enemy *p = enemy_find(id);

    if (!p)
        return ENEMY_GONE;
    if (p->state & FIGHTER_BLINK)
        return ENEMY_BLINKS;
    if (p->state & FIGHTER_DEAD)
        return ENEMY_DIES;
    return ENEMY_FIGHTS;
}

void enemy_totals_clear(void)
{
    enemies_created = 0;
    enemies_removed = 0;
    enemies_killed = 0;
}

void enemy_total_add(s32 event)
{
    switch (event) {
    case ENEMY_CREATED:
        enemies_created++;
        break;
    case ENEMY_REMOVED:
        enemies_removed++;
        break;
    case ENEMY_KILLED:
        enemies_killed++;
        break;
    }
}

s32 enemy_total(s32 event)
{
    switch (event) {
    case ENEMY_CREATED:
        return enemies_created;
    case ENEMY_REMOVED:
        return enemies_removed;
    case ENEMY_KILLED:
        return enemies_killed;
    }
    return -1;
}

s32 enemy_count(s32 which)
{
    switch (which) {
    case ENEMY_COUNT_ALL:
        return enemy_count_all;
    case ENEMY_COUNT_SOLID:
        return enemy_count_solid;
    }
    return enemy_count_alive;
}

void enemy_count_update(void)
{
    Enemy *p;

    enemy_first_id = ENEMY_NO_ID;
    enemy_first_living_id = ENEMY_NO_ID;
    enemy_count_all = 0;
    enemy_count_solid = 0;
    enemy_count_alive = 0;
    for (p = enemy_list; p; p = p->older) {
        enemy_count_all++;
        if (p->id < enemy_first_id)
            enemy_first_id = p->id;
        if (!(p->state & FIGHTER_DEAD)) {
            enemy_count_alive++;
            if (p->id < enemy_first_living_id)
                enemy_first_living_id = p->id;
        }
        if (!(p->state & FIGHTER_BLINK))
            enemy_count_solid++;
    }
    if (enemy_first_id == ENEMY_NO_ID)
        enemy_first_id = 0;
    if (enemy_first_living_id == ENEMY_NO_ID)
        enemy_first_living_id = 0;
}

s32 enemy_slot_take(Enemy *p)
{
    s32 i;

    for (i = 0; i < ENEMY_SLOTS; i++) {
        if (enemy_slots[i] == 0) {
            enemy_slots[i] = p;
            return i;
        }
    }
    return ENEMY_SLOTS - 1;
}

static __inline__ f32 ground_distance_squared(const Vec *a, const Vec *b)
{
    f32 x = a->x - b->x, z = a->z - b->z;

    return x * x + z * z;
}

void enemy_distances_update(Enemy *p)
{
    s32 index = p->index;
    Enemy **other = enemy_slots;
    s32 i;
    f32 *distance;

    for (i = 0, distance = enemy_distances[index]; i < ENEMY_SLOTS; other++, i++, distance++) {
        if (*other) {
            if (*other != p)
                *distance = ground_distance_squared(&p->position, &(*other)->position);
        }
    }
}

/* Two slots in each frame, half the table apart. */
void enemy_distances_run(void)
{
    Enemy *p;

    p = enemy_slots[game_tick % ENEMY_SLOTS];
    if (p && (p->kind == ACTOR_ENEMY || p->kind == ACTOR_CIVILIAN))
        enemy_distances_update(p);
    p = enemy_slots[(game_tick + ENEMY_SLOTS / 2) % ENEMY_SLOTS];
    if (p && (p->kind == ACTOR_ENEMY || p->kind == ACTOR_CIVILIAN))
        enemy_distances_update(p);
}

void enemy_feelings_clear(void)
{
    Enemy *p;

    for (p = enemy_list; p; p = p->older) {
        p->angry = 0;
        p->fear = 0;
    }
}

void enemy_scare_all(void)
{
    Enemy *p;

    for (p = enemy_list; p; p = p->older) {
        if (p->on_screen)
            p->fear += 1000;
        else
            p->fear += 500;
    }
}

void enemy_send_all(s32 order)
{
    Enemy *p;

    for (p = enemy_list; p; p = p->older)
        message_send(p->id, order, 0);
}

void enemy_send_all_value(s32 order, s32 value)
{
    Enemy *p;

    for (p = enemy_list; p; p = p->older)
        message_send(p->id, order, sizeof(value))->value = value;
}

void enemy_home_set_all(const Vec *home)
{
    Enemy *p;

    for (p = enemy_list; p; p = p->older)
        p->home = *home;
}

Part *enemy_part_find(s32 type, Enemy *p)
{
    switch (type) {
    case PART_WAIST:
        return &p->parts[PART_WAIST];
    case PART_CHEST:
        return &p->parts[PART_CHEST];
    case PART_NECK:
        return &p->parts[PART_NECK];
    case PART_HEAD:
        return &p->parts[PART_HEAD];
    case PART_RIGHT_ARM:
        return &p->parts[PART_RIGHT_ARM];
    case PART_RIGHT_FOREARM:
        return &p->parts[PART_RIGHT_FOREARM];
    case PART_RIGHT_HAND:
        return &p->parts[PART_RIGHT_HAND];
    case PART_LEFT_ARM:
        return &p->parts[PART_LEFT_ARM];
    case PART_LEFT_FOREARM:
        return &p->parts[PART_LEFT_FOREARM];
    case PART_LEFT_HAND:
        return &p->parts[PART_LEFT_HAND];
    case PART_RIGHT_THIGH:
        return &p->parts[PART_RIGHT_THIGH];
    case PART_RIGHT_SHIN:
        return &p->parts[PART_RIGHT_SHIN];
    case PART_RIGHT_FOOT:
        return &p->parts[PART_RIGHT_FOOT];
    case PART_LEFT_THIGH:
        return &p->parts[PART_LEFT_THIGH];
    case PART_LEFT_SHIN:
        return &p->parts[PART_LEFT_SHIN];
    case PART_LEFT_FOOT:
        return &p->parts[PART_LEFT_FOOT];
    }
    return 0;
}

void enemy_run(Enemy *p)
{
    Command *command;
    f32 near_limit;

    p->distance = vec_distance(&p->center, &camera.position);
    if (p->distance > 20.0f && camera_misses(&p->center))
        p->on_screen = p->visible = 0;
    else
        p->on_screen = p->visible = 1;

    if ((game_flags & GAME_END_ENEMIES) || (p->flags & ACTOR_REMOVE)) {
        enemy_list_remove(p);
        task_delete(p);
        return;
    }

    for (command = message_find(p->id, p->parent->id); command; command = message_find_next()) {
        switch (command->code) {
        case MESSAGE_DELETE:
            enemy_list_remove(p);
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
        case MESSAGE_FOLLOW:
            p->leader = command->arg.value;
            break;
        case MESSAGE_SPARE:
            p->spare_order = command->arg.value;
            break;
        case MESSAGE_PLAY_MOTION:
            if (p->flags & ACTOR_ASLEEP)
                motion_set(p, command->arg.value);
            else
                motion_start(p, command->arg.value);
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
        case MESSAGE_SET_AIM_ORDER:
            p->target_rank = command->arg.value;
            break;
        case MESSAGE_SET_HOME:
            p->home = command->arg.vec;
            break;
        case MESSAGE_MOVE_HOME:
            VEC_INC(p->home, command->arg.vec);
            break;
        case MESSAGE_CALM_DOWN:
            p->age = -500;
            break;
        case MESSAGE_DROP_PARENT:
            p->parent = 0;
            break;
        }
    }
    if (game_flags & GAME_HIDE_ENEMIES)
        return;
    if (p->flags & ACTOR_ASLEEP)
        return;

    near_limit = 120 - (u32)enemy_count(ENEMY_COUNT_ALL) * 10;
    if (near_limit < 50.0f)
        near_limit = 50.0f;
    if (p->distance < near_limit || (p->id == camera.target && p->distance < near_limit * 1.5))
        p->detail = ENEMY_NEAR;
    else if (p->distance > near_limit * 3.0f)
        p->detail = ENEMY_FAR;
    else
        p->detail = ENEMY_MIDDLE;

    if (MOTION_FLAGS(p) & MF_HIT) {
        SELECT_LAYER(enemy_layer_hit);
        enemy_layer = ENEMY_LAYER_HIT;
    } else {
        SELECT_LAYER(enemy_layer_normal);
        enemy_layer = ENEMY_LAYER_NORMAL;
        p->score = 0;
    }

    if (!(game_flags & GAME_STOP_ENEMIES)) {
        p->age++;
        if (p->on_screen || p->distance < 100.0f)
            p->age++;
        if (p->distance > draw_distance)
            p->flags |= ACTOR_REMOVE;

        if ((p->index & 7) == (game_tick & 7)) {
            if (camera_line_clear(&p->parts[PART_HEAD].pos, p->id)) {
                p->unseen_time = 0;
            } else {
                p->unseen_time += 7;
                if (p->unseen_time > 300 && camera.target == p->id)
                    enemy_die(p);
            }
        }

        if (p->safe_time > 0)
            p->safe_time--;
        if (p->update)
            p->update(p);

        if (p->state & FIGHTER_DEAD) {
            p->dead_time++;
            if (p->ground == GROUND_NONE && p->dead_time > 10 && (p->dead_time & 1))
                p->dead_time++;
            if (!p->on_screen || p->unseen_time > 60)
                p->dead_time += 60;
            if (enemy_explosion_update(p)) {
                score_enemy_defeated(p->last_player, p);
                p->flags |= ACTOR_REMOVE;
            }
        }
    } else {
        enemy_draw(p);
    }

    SELECT_LAYER(world_layer);
    if (enemy_kinds[p->type].draw)
        enemy_kinds[p->type].draw(p);
    enemy_attack_flash_draw(p);
    target_mark_attack_draw(p);
}

void enemy_weapon_search(Part *part)
{
    Part *child;

    if (part->weapon >= 0) {
        if (weapon_models[part->weapon].priority > weapon_best_priority) {
            weapon_best_priority = weapon_models[part->weapon].priority;
            part->owner->weapon = weapon_models[part->weapon].weapon;
            part->owner->burst = part->owner->shots = weapon_models[part->weapon].shots;
        }
    }
    for (child = part->child; child; child = child->next)
        enemy_weapon_search(child);
}

void enemy_weapon_choose(Enemy *p)
{
    weapon_best_priority = -1;
    p->weapon = -1;
    enemy_weapon_search(p->parts);
}

void enemy_take_prop(Enemy *p, Prop *prop)
{
    p->parts[PART_RIGHT_HAND].weapon = prop->weapon;
    p->parts[PART_RIGHT_HAND].held = prop->type;
    p->parts[PART_RIGHT_HAND].weapon_model = prop->model;
    p->fear = 0;
    p->angry += 300;
    prop->flags = ACTOR_REMOVE;
    enemy_weapon_choose(p);
}

/* A negative frame is the id of the person that the hand holds. */
void enemy_take_hostage(Enemy *p, Enemy *hostage)
{
    p->parts[PART_RIGHT_HAND].weapon = 0;
    p->parts[PART_RIGHT_HAND].held = -hostage->id;
    p->parts[PART_RIGHT_HAND].weapon_model = 0;
    p->fear = 0;
    p->angry += 300;
    message_send(hostage->id, MESSAGE_PUSH_MODE, sizeof(s32))->value = CIVILIAN_HELD;
    enemy_weapon_choose(p);
}

void enemy_part_models_set(Part *part)
{
    s32 i;

    for (i = 0; i < 4; i++)
        part->models[i] = enemy_kinds[part->owner->type].part_models[i][part->state][part->type];
}

void enemy_part_init(Part *part, Enemy *p)
{
    const Vec *offset = &JOINT(p, part).offset;
    f32 mass = JOINT(p, part).mass;
    f32 inertia;

    part->angle = vec_zero;
    part->spin = vec_zero;
    part->twist = vec_zero;
    part->force = vec_zero;
    part->torque = vec_zero;

    inertia = JOINT(p, part).inertia[0];
    part->inertia.x = (offset->y * offset->y + offset->z * offset->z) * mass + inertia;
    part->inverse.x = 1.0f / part->inertia.x;
    inertia = JOINT(p, part).inertia[1];
    part->inertia.y = (offset->x * offset->x + offset->z * offset->z) * mass + inertia;
    part->inverse.y = 1.0f / part->inertia.y;
    inertia = JOINT(p, part).inertia[2];
    part->inertia.z = (offset->y * offset->y + offset->x * offset->x) * mass + inertia;
    part->inverse.z = 1.0f / part->inertia.z;
    part->mass = mass;

    part->state = PART_WHOLE;
    part->mode = PART_STEADY;
    part->timer = 0;
    part->owner = p;
    part->mask = 1 << part->type;
    part->health = enemy_kinds[p->type].health[part->type];
    enemy_part_models_set(part);
    part->weapon = enemy_kinds[p->type].weapons[part->type];
    if (!(part->weapon & NO_WEAPON)) {
        part->held = 0;
        part->weapon_model = weapon_models[part->weapon].model;
    }
}

#define LINK(i, up, side, down) \
    part = &p->parts[i]; \
    part->parent = up; \
    part->next = side; \
    part->child = down; \
    part->type = i; \
    enemy_part_init(part, p)

void enemy_parts_init(Enemy *p)
{
    f32 unused[16];
    Part *part;

    LINK(PART_WAIST, 0, 0, &p->parts[PART_CHEST]);
    LINK(PART_CHEST, &p->parts[PART_WAIST], &p->parts[PART_RIGHT_THIGH], &p->parts[PART_NECK]);
    LINK(PART_NECK, &p->parts[PART_CHEST], &p->parts[PART_RIGHT_ARM], &p->parts[PART_HEAD]);
    LINK(PART_HEAD, &p->parts[PART_NECK], 0, 0);
    LINK(PART_RIGHT_ARM, &p->parts[PART_CHEST], &p->parts[PART_LEFT_ARM], &p->parts[PART_RIGHT_FOREARM]);
    LINK(PART_RIGHT_FOREARM, &p->parts[PART_RIGHT_ARM], 0, &p->parts[PART_RIGHT_HAND]);
    LINK(PART_RIGHT_HAND, &p->parts[PART_RIGHT_FOREARM], 0, 0);
    LINK(PART_LEFT_ARM, &p->parts[PART_CHEST], 0, &p->parts[PART_LEFT_FOREARM]);
    LINK(PART_LEFT_FOREARM, &p->parts[PART_LEFT_ARM], 0, &p->parts[PART_LEFT_HAND]);
    LINK(PART_LEFT_HAND, &p->parts[PART_LEFT_FOREARM], 0, 0);
    LINK(PART_RIGHT_THIGH, &p->parts[PART_WAIST], &p->parts[PART_LEFT_THIGH], &p->parts[PART_RIGHT_SHIN]);
    LINK(PART_RIGHT_SHIN, &p->parts[PART_RIGHT_THIGH], 0, &p->parts[PART_RIGHT_FOOT]);
    LINK(PART_RIGHT_FOOT, &p->parts[PART_RIGHT_SHIN], 0, 0);
    LINK(PART_LEFT_THIGH, &p->parts[PART_WAIST], 0, &p->parts[PART_LEFT_SHIN]);
    LINK(PART_LEFT_SHIN, &p->parts[PART_LEFT_THIGH], 0, &p->parts[PART_LEFT_FOOT]);
    LINK(PART_LEFT_FOOT, &p->parts[PART_LEFT_SHIN], 0, 0);
    enemy_place(p);
}

void enemy_init(Enemy *p, Vehicle *parent)
{
    Vec ground_velocity, normal;
    f32 depth;

    p->dead_time = 0;
    p->state = 0;
    p->age = 0;
    p->distance = 0.0f;
    p->detail = ENEMY_NEAR;
    p->target_rank = 0;
    p->life = enemy_kinds[p->type].life;
    p->unseen_time = 30;
    p->safe_time = 0;
    p->breaking = 0;
    p->ground = GROUND_NONE;
    p->shadow_matrix = mat_identity;
    p->on_screen = 0;
    p->visible = 0;
    p->last_player = -1;
    p->score = 0;
    p->part_score = 0;
    p->combo = 0;
    p->combo_step = 1;
    p->wing_angle = 0.0f;
    p->last_flame = 0.0f;
    p->flame_time = 0;
    p->modes[2] = p->modes[1] = p->modes[0] = enemy_kinds[p->type].mode;
    p->now_mode = 0;
    p->ai_count = 0;
    p->ai_count2 = 0;
    p->ai_count3 = 0;
    p->aim_time = 0;
    p->jump_speed = 0.0f;
    p->spare1 = 0.0f;
    p->goal_offset = vec_zero;
    p->jump_velocity = vec_zero;
    p->angry = 0;
    p->fear = 0;
    p->ai_state = AI_NOMOVE;
    p->attack_style = 0;
    p->shots = 0;
    p->burst = 0;
    p->grounded = 1;
    p->ai_vector = vec_zero;
    p->goal = p->position;
    p->ground_velocity = vec_zero;
    p->leader = 0;
    p->spare_order = 0;
    p->spare2 = 0;
    p->push_time = 0;
    p->push = vec_zero;
    p->extra_damage = 0;
    p->spare5 = 0;
    p->spare4 = 0;
    p->spare3 = 0;
    p->spin = vec_zero;
    p->velocity = vec_zero;
    p->home = p->position;

    if (parent) {
        parent->rider = p->id;
        mat_push_unit();
        translate(&parent->position);
        mat_multiply(&parent->matrix);
        mat_apply(p->position, &p->position);
        p->rotation.y += parent->rotation.y;
        mat_pop();

        p->position.y += 15.0f;
        depth = ground_below(&p->position, -95.0f, FACES_FOR_ENEMIES, &normal, &ground_velocity);
        if (depth < 0.0f) {
            p->position.y -= depth + 95.0f;
            p->home.y -= depth + 80.0f;
            p->ground_velocity = p->velocity = ground_velocity;
        } else {
            p->position.y -= 15.0f;
            p->ground_velocity = p->velocity = parent->velocity;
        }
        p->parent = (Actor *)parent;
    } else {
        p->parent = 0;
        if (!(motion_table[enemy_hit_motions[enemy_kinds[p->type].hit_motions][0][0][0]].flags & MF_FLY)) {
            p->position.y += 15.0f;
            depth = ground_below(&p->position, -95.0f, FACES_FOR_ENEMIES, &normal, &ground_velocity);
            if (depth < 0.0f) {
                p->position.y -= depth + 95.0f;
                p->home.y -= depth + 80.0f;
                p->ground_velocity = p->velocity = vec_zero;
            } else {
                p->position.y -= 15.0f;
            }
        }
    }

    p->center.x = p->position.x;
    p->center.y = p->position.y + enemy_kinds[p->type].height * 10.0f;
    p->center.z = p->position.z;
    p->goal = p->position;
    p->old_center = p->center;
    p->aim = player_position;
    p->aim_velocity = player_velocity;
    p->motion_stretch = 1.0f;
    p->extra_stretch = 0.0f;
    p->stiff_time = ENEMY_STIFF;
    p->body_offset.x = 0.0f;
    p->body_offset.y = enemy_kinds[p->type].height * 10.0f;
    p->body_offset.z = 0.0f;
    p->body_offset_step = vec_zero;
    p->hit_count = 0;
    p->hit_motions = enemy_kinds[p->type].hit_motions;
    p->parts_left = -1;
    p->hit_time = 0;
    enemy_parts_init(p);
    motion_set(p, MOTION_STAND);
    p->frame_time = 0.0f;
    p->end_pose = 0;
    enemy_weapon_choose(p);
}

Enemy *enemy_create(f32 x, f32 y, f32 z, s32 angle_x, s32 angle_y, s32 angle_z, Vehicle *parent, s32 type)
{
    Enemy *p;

    p = task_create_before(sizeof(Enemy), enemy_run, enemy_task_place);
    if (p) {
        p->kind = ACTOR_ENEMY;
        p->id = actor_new_id();
        p->flags = 0;
        p->update = ai_update;
        p->draw = enemy_part_draw;
        p->type = type;
        p->position.x = x;
        p->position.y = y;
        p->position.z = z;
        p->rotation.x = 0;
        p->rotation.y = angle_y;
        p->rotation.z = 0;
        enemy_init(p, parent);
        enemy_list_add(p);
        enemy_distances_update(p);
        enemy_count_all++;
        enemy_count_solid++;
        enemy_count_alive++;
        return p;
    }
    return 0;
}

s32 enemy_create_id(f32 x, f32 y, f32 z, s32 angle_x, s32 angle_y, s32 angle_z, Vehicle *parent, s32 type)
{
    Enemy *p = enemy_create(x, y, z, angle_x, angle_y, angle_z, parent, type);

    if (p)
        return p->id;
    return 0;
}
