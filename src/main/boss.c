#include "translate.h"
#include "enemy.h"
#include "fast_sqrt.h"
#include "camera.h"
#include "boss.h"
#include "task.h"
#include "message.h"
#include "game.h"
#include "ai.h"
#include "effect.h"
#include "ground.h"
#include "layer.h"
#include "player.h"
#include "stage.h"
#include "vector.h"
#include "matrix.h"

/* Values for each part and frame of a motion: position and rotation */
#define KEY_SIZE 6

#define LOWER(low, value) \
    if (value < low) \
        low = value

#define RAISE(high, value) \
    if (value > high) \
        high = value

#define SET_BOUNDS(boss) \
    if (boss->part_count) { \
        x = (low_x + high_x) / 2.0f; \
        y = (low_y + high_y) / 2.0f; \
        z = (low_z + high_z) / 2.0f; \
        boss->middle.x = x; \
        boss->middle.y = y; \
        boss->middle.z = z; \
        x = high_x - x; \
        y = high_y - y; \
        z = high_z - z; \
        boss->radius = x * x + y * y + z * z + boss->margin; \
    } else { \
        boss->middle.x = 0.0f; \
        boss->middle.y = 0.0f; \
        boss->middle.z = 0.0f; \
        boss->center = boss->position; \
        boss->radius = 90000.0f; \
    }

extern void model_draw();
extern void boss_back_blast_create();

void boss_part_set_frames(BossPart *part)
{
    mat_push_unit();
    MAT_ROTATE(mat_rotate_y, part->owner->rotation.y);
    MAT_ROTATE(mat_rotate_x, part->owner->rotation.x);
    MAT_ROTATE(mat_rotate_z, part->owner->rotation.z);
    MAT_ROTATE(mat_rotate_z, part->rotation.z);
    MAT_ROTATE(mat_rotate_y, part->rotation.y);
    MAT_ROTATE(mat_rotate_x, part->rotation.x);
    MAT_ROTATE(mat_rotate_z, part->twist.z);
    MAT_ROTATE(mat_rotate_y, part->twist.y);
    MAT_ROTATE(mat_rotate_x, part->twist.x);
    mat_store(&part->frame);
    mat_unit();
    MAT_ROTATE(mat_rotate_x, -part->twist.x);
    MAT_ROTATE(mat_rotate_y, -part->twist.y);
    MAT_ROTATE(mat_rotate_z, -part->twist.z);
    MAT_ROTATE(mat_rotate_x, -part->rotation.x);
    MAT_ROTATE(mat_rotate_y, -part->rotation.y);
    MAT_ROTATE(mat_rotate_z, -part->rotation.z);
    MAT_ROTATE(mat_rotate_z, -part->owner->rotation.z);
    MAT_ROTATE(mat_rotate_x, -part->owner->rotation.x);
    MAT_ROTATE(mat_rotate_y, -part->owner->rotation.y);
    mat_store(&part->inverse);
    mat_pop();
}

void boss_list_init(void)
{
    boss_list = 0;
}

void boss_list_add(Boss *boss)
{
    if (boss_list == 0) {
        boss->newer = boss->older = 0;
        boss_list = boss;
    } else {
        boss->older = boss_list;
        boss_list->newer = boss;
        boss->newer = 0;
        boss_list = boss;
    }
    boss->index = enemy_slot_take(boss);
    enemy_total_add(ENEMY_CREATED);
}

void boss_list_remove(Boss *boss)
{
    if (boss) {
        message_send(boss->id | MESSAGE_FOR_CHILDREN, BOSS_COMMAND_DELETE, 0);
        if (boss_list == boss) {
            boss_list = boss->older;
            if (boss_list)
                boss_list->newer = 0;
        } else {
            boss->newer->older = boss->older;
            if (boss->older)
                boss->older->newer = boss->newer;
        }
        enemy_slots[boss->index] = 0;
        enemy_total_add(ENEMY_REMOVED);
    }
}

Boss *boss_find(s32 id)
{
    Boss *boss;

    for (boss = boss_list; boss; boss = boss->older) {
        if (!(boss->flags & BOSS_REMOVE) && boss->id == id)
            return boss;
    }
    return 0;
}

/* -1 is no boss, 0 alive, 1 fading, 2 dead. */
s32 boss_condition(s32 id)
{
    Boss *boss = boss_find(id);

    if (!boss)
        return -1;
    if (boss->state & BOSS_FADING)
        return 1;
    if (boss->state & BOSS_DEAD)
        return 2;
    return 0;
}

/* The paused and fading bosses are not solid. */
s32 boss_count(s32 which)
{
    s32 count = 0;
    Boss *boss;

    for (boss = boss_list; boss; boss = boss->older) {
        if (which >= ENEMY_COUNT_SOLID && ((boss->flags & BOSS_PAUSED) || (boss->state & BOSS_FADING)))
            continue;
        if (which >= ENEMY_COUNT_ALIVE && ((boss->flags & BOSS_REMOVE) || (boss->state & BOSS_DEAD)))
            continue;
        count++;
    }
    return count;
}

void boss_send_all(s32 command)
{
    Boss *boss;

    for (boss = boss_list; boss; boss = boss->older)
        message_send(boss->id, command, 0);
}

static __inline__ void start_motion(Boss *boss, const f32 *keys, s32 frames)
{
    boss->keys = keys;
    boss->frame = 0;
    boss->frames = frames;
}

static __inline__ void set_motion(Boss *boss, const f32 *keys, s32 frames)
{
    f32 x, y, z;
    f32 low_x, low_y, low_z;
    f32 high_x, high_y, high_z;
    u32 i;

    start_motion(boss, keys, frames);
    high_x = high_y = high_z = -1000000.0f;
    low_x = low_y = low_z = 1000000.0f;
    for (i = 0; i < boss->part_count; i++) {
        BossPart *part = &boss->parts[i];
        s32 key = i * boss->frames * KEY_SIZE;

        x = part->position.x = boss->keys[key];
        y = part->position.y = boss->keys[key + 1];
        z = part->position.z = -boss->keys[key + 2];
        LOWER(low_x, x);
        LOWER(low_y, y);
        LOWER(low_z, z);
        RAISE(high_x, x);
        RAISE(high_y, y);
        RAISE(high_z, z);
        if (!(part->flags & (BOSS_PART_AIM_X | BOSS_PART_FREE_X)))
            part->rotation.x = boss->keys[key + 3] * 32768.0 / 3.14159265;
        if (!(part->flags & (BOSS_PART_AIM_Y | BOSS_PART_FREE_Y)))
            part->rotation.y = boss->keys[key + 4] * 32768.0 / 3.14159265;
        if (!(part->flags & (BOSS_PART_AIM_Z | BOSS_PART_FREE_Z)))
            part->rotation.z = -TO_ANGLE(boss->keys[key + 5]);
    }
    SET_BOUNDS(boss);
}

void boss_motion_start(Boss *boss, s32 motion)
{
    if (boss_kinds[boss->type].motions) {
        rom_bank_select(BANK_MOTION);
        boss->motion = motion;
        set_motion(boss, boss_kinds[boss->type].motions[motion].keys,
                   boss_kinds[boss->type].motions[motion].length);
    }
}

void boss_motion_init(Boss *boss)
{
    f32 low_x, low_y, low_z, high_x, high_y, high_z;
    BossPart *part;
    f32 x, y, z;
    u32 i;
    s32 key;

    if (boss_kinds[boss->type].motions) {
        rom_bank_select(BANK_MOTION);
        start_motion(boss, boss_kinds[boss->type].motions[boss->motion].keys,
                     boss_kinds[boss->type].motions[boss->motion].length);
        high_x = high_y = high_z = -1000000.0f;
        low_x = low_y = low_z = 1000000.0f;
        mat_push_unit();
        translate(&boss->position);
        mat_rotate_yxz(&boss->rotation);
        for (i = 0; i < boss->part_count; i++) {
            part = &boss->parts[i];
            key = i * boss->frames * KEY_SIZE;
            x = part->position.x = boss->keys[key];
            y = part->position.y = boss->keys[key + 1];
            z = part->position.z = -boss->keys[key + 2];
            LOWER(low_x, x);
            LOWER(low_y, y);
            LOWER(low_z, z);
            RAISE(high_x, x);
            RAISE(high_y, y);
            RAISE(high_z, z);
            part->rotation.x = TO_ANGLE(boss->keys[key + 3]);
            part->rotation.y = TO_ANGLE(boss->keys[key + 4]);
            part->rotation.z = -TO_ANGLE(boss->keys[key + 5]);
            mat_push();
            TRANSLATE(part->position);
            mat_apply(vec_zero, &part->place);
            mat_rotate_zyx(&part->rotation);
            mat_rotate_zyx(&part->twist);
            mat_store(&part->matrix);
            mat_pop();
            boss_part_set_frames(part);
        }
        SET_BOUNDS(boss);
        mat_pop();
    }
}

void boss_motion_step(Boss *boss)
{
    u32 i;

    if (boss_kinds[boss->type].motions) {
        rom_bank_select(BANK_MOTION);
        if (boss->frame < boss->frames - 1) {
            boss->frame++;
            for (i = 0; i < boss->part_count; i++) {
                BossPart *part = &boss->parts[i];
                s32 key;
                Vec aim;

                part->last_life = part->life;
                key = (i * boss->frames + boss->frame) * KEY_SIZE;
                part->position.x = boss->keys[key];
                part->position.y = boss->keys[key + 1];
                part->position.z = -boss->keys[key + 2];
                if (part->flags) {
                    part->rotation.x = (s16)part->rotation.x;
                    part->rotation.y = (s16)part->rotation.y;
                    VEC_SUB(aim, boss->eye, part->place);
                    mat_push_unit();
                    mat_rotate_yxz_back(&boss->rotation);
                    mat_apply(aim, &aim);
                    mat_pop();
                    if (part->flags & BOSS_PART_AIM_X) {
                        s16 angle = atan2_angle(aim.y, FAST_SQRT(aim.x * aim.x + aim.z * aim.z));
                        part->rotation.x = (part->rotation.x * 15 + angle) / 16;
                    } else if (!(part->flags & BOSS_PART_FREE_X)) {
                        part->rotation.x = TO_ANGLE(boss->keys[key + 3]);
                    }
                    if (part->flags & BOSS_PART_AIM_Y) {
                        s16 angle = atan2_angle(-aim.x, aim.z);
                        part->rotation.y = (part->rotation.y * 15 + angle) / 16;
                    } else if (!(part->flags & BOSS_PART_FREE_Y)) {
                        part->rotation.y = TO_ANGLE(boss->keys[key + 4]);
                    }
                    if (!(part->flags & BOSS_PART_AIM_Z)) {
                        if (!(part->flags & BOSS_PART_FREE_Z))
                            part->rotation.z = -TO_ANGLE(boss->keys[key + 5]);
                    }
                } else {
                    part->rotation.x = TO_ANGLE(boss->keys[key + 3]);
                    part->rotation.y = TO_ANGLE(boss->keys[key + 4]);
                    part->rotation.z = -TO_ANGLE(boss->keys[key + 5]);
                }
                boss_part_set_frames(part);
            }
        }
    }
}

void boss_part_damage(BossPart *part)
{
    s32 life = (u16)part->life;

    if (life > 0 && life < 10) {
        if (part->stage <= BOSS_PART_NEW) {
            part->stage = BOSS_PART_DAMAGED;
            flipbook_create(&part->place, &vec_zero, 0, FLIPBOOK_BOSS_FIRE, FAST_SQRT(part->radius) * 0.1);
            part->model = part->owner->models[part->stage][part->index];
        }
    } else if (part->stage <= BOSS_PART_DAMAGED) {
        boss_back_blast_create(part->owner, 2.0);
        part->stage = BOSS_PART_BROKEN;
        part->model = part->owner->models[BOSS_PART_BROKEN][part->index];
    }
}

void boss_defeat(Boss *boss)
{
    if (!(boss->state & BOSS_DEAD)) {
        enemy_total_add(ENEMY_KILLED);
        score_boss_defeated(boss);
        boss->dead_time = 0;
        boss->life = 0;
        boss->state |= BOSS_DEAD;
    }
}

void boss_parts_draw(Boss *boss)
{
    u32 i;

    mat_push_unit();
    translate(&boss->position);
    mat_rotate_yxz(&boss->rotation);
    mat_apply(boss->middle, &boss->center);
    for (i = 0; i < boss->part_count; i++) {
        BossPart *part = &boss->parts[i];

        mat_push();
        TRANSLATE(part->position);
        mat_apply(vec_zero, &part->place);
        mat_rotate_zyx(&part->rotation);
        mat_rotate_zyx(&part->twist);
        if (enemy_layer == 1) {
            enemy_models_drawn++;
            if (--enemy_models_left < 0 && model_limit)
                layer_select(world_layer);
        } else if (enemy_layer == 2) {
            enemy_hit_models_drawn++;
            if (--enemy_hit_models_left < 0) {
                SELECT_LAYER(enemy_layer_normal);
                if (--enemy_models_left < 0 && model_limit)
                    layer_select(world_layer);
            }
        }
        model_draw(part->model);
        mat_store(&part->matrix);
        mat_pop();
    }
    mat_pop();
}

void boss_run(Boss *boss)
{
    Command *command;

    boss->distance = vec_distance(&boss->position, &camera.position);
    if ((game_flags & GAME_END_ENEMIES) || (boss->flags & BOSS_REMOVE)) {
        boss_list_remove(boss);
        task_delete(boss);
        return;
    }
    for (command = message_find(boss->id, boss->parent->id); command; command = message_find_next()) {
        switch (command->code) {
        case BOSS_COMMAND_DELETE:
            boss_list_remove(boss);
            task_delete(boss);
            return;
        case BOSS_COMMAND_PAUSE:
            boss->flags |= BOSS_PAUSED;
            break;
        case BOSS_COMMAND_RESUME:
            boss->flags &= ~BOSS_PAUSED;
            break;
        case BOSS_COMMAND_PARENT:
            boss->parent = actor_find(command->arg.value);
            break;
        case BOSS_COMMAND_MODE:
            boss->mode = command->arg.value;
            break;
        case BOSS_COMMAND_GOAL:
            boss->goal = command->arg.vec;
            break;
        case BOSS_COMMAND_POSITION:
            boss->position = command->arg.vec;
            break;
        case BOSS_COMMAND_VELOCITY:
            boss->velocity = command->arg.vec;
            break;
        case BOSS_COMMAND_CAMERA_RANK:
            boss->target_rank = command->arg.value;
            break;
        }
    }
    if ((game_flags & GAME_HIDE_ENEMIES) || (boss->flags & BOSS_PAUSED))
        return;
    SELECT_LAYER(enemy_layer_normal);
    enemy_layer = 1;
    if (!(game_flags & GAME_STOP_ENEMIES)) {
        Vec way;
        Vec normal;
        f32 time;
        Vehicle *hit;

        boss->age++;
        boss->on_screen = boss->visible = 1;
        if (boss->distance > draw_distance * 2.0f)
            boss->flags |= BOSS_REMOVE;
        way = camera.position;
        VEC_DEC(way, boss->center);
        if (ground_hit_line(&boss->center, &way, &time, &normal, &hit, FACES_FOR_SHOTS))
            boss->unseen_time++;
        else
            boss->unseen_time = 0;
        if (boss->safe_time > 0)
            boss->safe_time--;
        if (boss->update)
            boss->update(boss);
        if (boss->state & BOSS_DEAD)
            boss->dead_time++;
        boss->hits_high = boss->hits = 0;
        boss->side = -1;
    } else {
        if (boss->draw && boss->visible)
            boss->draw(boss);
    }
    SELECT_LAYER(world_layer);
    if (boss_kinds[boss->type].draw)
        boss_kinds[boss->type].draw(boss);
}

void boss_parts_init(Boss *boss)
{
    u32 i;

    rom_bank_select(BANK_COLLISION);
    boss->margin = 0.0f;
    for (i = 0; i < boss->part_count; i++) {
        boss->parts[i].owner = boss;
        boss->parts[i].position = vec_zero;
        boss->parts[i].rotation.x = boss->parts[i].rotation.y = boss->parts[i].rotation.z = 0;
        boss->parts[i].twist.x = boss->parts[i].twist.y = boss->parts[i].twist.z = 0;
        boss->parts[i].model = boss->models[0][i];
        boss->parts[i].index = i;
        boss->parts[i].radius = -1.0f;
        boss->parts[i].place = boss->position;
        if (boss_kinds[boss->type].collisions) {
            boss->parts[i].collision = boss_kinds[boss->type].collisions[i];
            if (boss->parts[i].collision.mesh) {
                boss->parts[i].radius = boss->parts[i].collision.mesh->normal.x;
                if (boss->margin < boss->parts[i].radius)
                    boss->margin = boss->parts[i].radius;
            }
        }
        boss->parts[i].last_life = boss->parts[i].life = boss_kinds[boss->type].life[i];
        boss->parts[i].flags = boss_kinds[boss->type].flags[i];
        boss->parts[i].stage = BOSS_PART_NEW;
        boss->parts[i].flash = 0;
        boss->parts[i].state = 0;
        boss->parts[i].factor = boss_kinds[boss->type].factors[i];
    }
}

Boss *boss_create(f32 x, f32 y, f32 z, s32 rx, s32 ry, s32 rz, Vehicle *parent, s32 type)
{
    Boss *boss;
    s32 i;
    f32 depth;
    Vec normal, speed;

    rom_bank_select(BANK_MOTION);
    boss = task_create_before(sizeof(Boss), boss_run, enemy_task_place);
    if (boss) {
        if (boss_count(ENEMY_COUNT_ALL) == 0)
            boss_gauge_start(type);
        boss->kind = ACTOR_BOSS;
        boss->id = actor_new_id();
        boss->flags = 0;
        boss->update = boss_update;
        boss->draw = boss_parts_draw;
        boss->type = type;
        boss->position.x = x;
        boss->position.y = y;
        boss->position.z = z;
        boss->rotation.x = rx;
        boss->rotation.y = ry;
        boss->rotation.z = rz;
        boss->velocity = vec_zero;
        boss->spin = vec_zero;
        boss->dead_time = 0;
        boss->state = 0;
        boss->age = 0;
        boss->life = boss_kinds[boss->type].full_life;
        boss->unseen_time = 0;
        boss->safe_time = 0;
        boss->on_screen = 0;
        boss->visible = 0;
        boss->breaking = 0;
        boss->spare1 = 0;
        boss->target_rank = 0;
        boss->parts_left = 0;
        boss->pose = mat_identity;
        boss->score = boss_kinds[boss->type].score;
        boss->middle = vec_zero;
        boss->center = boss->position;
        boss->radius = 90000.0f;
        boss->part_count = boss_kinds[boss->type].count;
        boss->models[0] = boss_kinds[boss->type].models[0];
        boss->models[1] = boss_kinds[boss->type].models[1];
        boss->models[2] = boss_kinds[boss->type].models[2];
        boss->models[3] = boss_kinds[boss->type].models[3];
        boss->mode = boss_kinds[boss->type].start_mode;
        boss->formation = 0;
        boss->step = 0;
        boss->attack_time = 0;
        boss->spare2 = 1;
        boss->phase = 0;
        boss->place = 0;
        boss->counter = 0;
        boss->work = 0;
        boss->timer = 0;
        boss->advance = boss->base_height = 0.0f;
        boss->focus = boss->stop_point = vec_zero;
        for (i = 0; i < 16; i++) {
            boss->spare4[i][0] = 0;
            boss->spare4[i][1] = 0;
        }
        for (i = 0; i < 4; i++) {
            boss->spare5[i] = 0;
            boss->spare6[i] = 0.0f;
            boss->spare7[i] = vec_zero;
        }
        boss->delta = vec_zero;
        boss->goal = boss->position;
        boss->spare3 = vec_zero;
        if (parent) {
            parent->rider = boss->id;
            mat_push_unit();
            translate(&parent->position);
            mat_rotate_yxz(&parent->rotation);
            mat_apply(boss->position, &boss->position);
            VEC_INC(boss->rotation, parent->rotation);
            mat_pop();
            boss->position.y += 50.0f;
            depth = ground_below(&boss->position, -51.0f, FACES_FOR_ENEMIES, &normal, &speed);
            if (depth < 0.0f) {
                boss->position.y -= depth + 51.0f;
                boss->velocity = speed;
            } else {
                boss->position.y -= 50.0f;
                boss->velocity = parent->velocity;
            }
            boss->parent = (Actor *)parent;
        } else {
            boss->parent = 0;
        }
        boss->goal = boss->position;
        boss->old_center = boss->position;
        boss->eye = player_position;
        boss->old_player_velocity = player_velocity;
        boss_parts_init(boss);
        boss->hit_toggle = 0;
        boss->side = -1;
        boss->hits = 0;
        boss->hits_high = 0;
        boss->motion = 0;
        boss_motion_init(boss);
        boss_list_add(boss);
        return boss;
    }
    return 0;
}

s32 boss_create_id(f32 x, f32 y, f32 z, s32 rx, s32 ry, s32 rz, Vehicle *parent, s32 type)
{
    Boss *boss = boss_create(x, y, z, rx, ry, rz, parent, type);

    if (boss)
        return boss->id;
    return 0;
}
