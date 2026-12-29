#include "translate.h"
#include "enemy.h"
#include "camera.h"
#include "pad.h"
#include "prop.h"
#include "task.h"
#include "message.h"
#include "game.h"
#include "ai.h"
#include "draw.h"
#include "effect.h"
#include "ground.h"
#include "player.h"
#include "shot.h"
#include "sound.h"
#include "vector.h"
#include "matrix.h"

extern void explosion_create();

enum {
    MODEL_LAUNCHER_FOOT = 2662,
    MODEL_LAUNCHER_BASE = 2663,
    MODEL_LAUNCHER_TUBE = 2664,
    MODEL_SHADOW = 4583,
    MODEL_GUN_MOUNT = 5820,
    MODEL_GUN_BASE = 6333,
    MODEL_GUN = 6334
};

enum { SCORE_MOUNT = 200, SCORE_LAUNCHER = 400 };

/* The buttons of the prop editor. The second pad moves the prop, the first pad selects it. */
enum {
    EDITOR_UP = 2,
    EDITOR_DOWN = 4,
    EDITOR_BACK = 0x10,
    EDITOR_AHEAD = 0x20,
    EDITOR_LEFT = 0x40,
    EDITOR_RIGHT = 0x80,
    EDITOR_CREATE = 1,
    EDITOR_NEXT = 2,
    EDITOR_PREVIOUS = 4
};

#define GUN_POSITION { 0.0f, -4.8f, 12.2f }
#define GUN_WAIT 180

#define HIDE_DISTANCE_SQUARED 560000.0
#define HIDE_DISTANCE_SQUARED_FAR 1960000.0

#define SPIN_STEP(spin) ((spin) * (32768.0 / 3.14159265))
#define ANGLES_COPY(a, b) ((a).x = (b).x, (a).y = (b).y, (a).z = (b).z)
#define SPIN(prop) \
    ((prop)->rotation.x += SPIN_STEP((prop)->spin.x), \
     (prop)->rotation.y += SPIN_STEP((prop)->spin.y), \
     (prop)->rotation.z += SPIN_STEP((prop)->spin.z))
#define FELL_OUT(prop) ((prop)->velocity.y < gravity * -300.0f)
#define KIND(prop) prop_kinds[(prop)->type]
#define OWNER(prop) ((Enemy *)(prop)->parent)
#define TRACE do { } while (0)

void prop_model_draw(Prop *prop)
{
    mat_push_unit();
    TRANSLATE(prop->position);
    mat_rotate_yxz(&prop->rotation);
    model_draw_prop(prop->model);
    mat_pop();
}

void prop_model_shadow_draw(Prop *prop)
{
    mat_push_unit();
    TRANSLATE(prop->position);

    mat_push();
    mat_rotate_yxz(&prop->rotation);
    model_draw_prop(prop->model);
    mat_pop();

    if (prop->rotation.y)
        mat_rotate_y(prop->rotation.y);
    mat_translate(0.0f, -3.0f, 0.0f);
    model_draw_prop(MODEL_SHADOW);
    mat_pop();
}

/* The prop rolls until it lies on its side. */
void prop_tumble_update(Prop *prop)
{
    Vec hit, normal, slide;
    s32 found;
    s16 angle;
    f32 speed;

    prop->velocity.y -= KIND(prop).height;
    found = ground_hit_sphere(&prop->position, &prop->velocity, KIND(prop).height, 16, &hit, &normal, &slide);
    prop->velocity.y += KIND(prop).height;

    if (found && (speed = -vec_dot(&normal, &prop->velocity)) > 0.0f) {
        prop->position = hit;
        VEC_INC_BY(prop->velocity, normal, speed);
        VEC_INC(prop->position, prop->velocity);
        VEC_INC_BY(prop->velocity, slide, 0.2);
        VEC_SCALE(prop->velocity, 0.8);
        VEC_INC_BY(prop->velocity, normal, speed * 0.6);

        angle = prop->rotation.x;
        if ((angle > -QUARTER_TURN && angle < 0) || angle > QUARTER_TURN) {
            if (prop->spin.x < 0.0f)
                prop->spin.x *= -0.9;
        } else {
            if (prop->spin.x > 0.0f)
                prop->spin.x *= -0.9;
        }
        angle = prop->rotation.z;
        if (angle < -QUARTER_TURN || (angle > 0 && angle < QUARTER_TURN)) {
            if (prop->spin.z < 0.0f)
                prop->spin.z *= -0.9;
        } else {
            if (prop->spin.z > 0.0f)
                prop->spin.z *= -0.9;
        }
        prop->spin.y *= 0.9;
    } else {
        VEC_INC(prop->position, prop->velocity);
        VEC_SCALE(prop->velocity, 0.98);
        VEC_SCALE(prop->spin, 0.99);
    }

    prop->velocity.y -= gravity * 1.1;
    SPIN(prop);
    if (FELL_OUT(prop))
        prop->flags |= PROP_REMOVE;
}

/* The prop rocks until it stands upright. */
void prop_upright_update(Prop *prop)
{
    Vec hit, normal, slide;
    s32 found;
    f32 speed;

    prop->velocity.y -= KIND(prop).height;
    found = ground_hit_sphere(&prop->position, &prop->velocity, KIND(prop).height, 16, &hit, &normal, &slide);
    prop->velocity.y += KIND(prop).height;

    if (found && (speed = -vec_dot(&normal, &prop->velocity)) > 0.0f) {
        prop->position = hit;
        VEC_INC_BY(prop->velocity, normal, speed);
        VEC_INC(prop->position, prop->velocity);
        VEC_INC_BY(prop->velocity, slide, 0.2);
        VEC_SCALE(prop->velocity, 0.8);
        VEC_INC_BY(prop->velocity, normal, speed * 0.85);

        if ((s16)prop->rotation.x < 0) {
            if (prop->spin.x < 0.0f)
                prop->spin.x *= -0.85;
        } else {
            if (prop->spin.x > 0.0f)
                prop->spin.x *= -0.85;
        }
        if ((s16)prop->rotation.z < 0) {
            if (prop->spin.z < 0.0f)
                prop->spin.z *= -0.85;
        } else {
            if (prop->spin.z > 0.0f)
                prop->spin.z *= -0.85;
        }
        prop->spin.y *= 0.7;
    } else {
        VEC_INC(prop->position, prop->velocity);
        VEC_SCALE(prop->velocity, 0.99);
    }

    prop->velocity.y -= gravity * 1.1;
    SPIN(prop);
    if (FELL_OUT(prop))
        prop->flags |= PROP_REMOVE;
}

void prop_wreck_update(Prop *prop)
{
    Vec hit, normal, slide;
    s32 found;
    f32 speed;

    prop->velocity.y -= KIND(prop).height;
    found = ground_hit_sphere(&prop->position, &prop->velocity, KIND(prop).height, 16, &hit, &normal, &slide);
    prop->velocity.y += KIND(prop).height;

    if (found && (speed = -vec_dot(&normal, &prop->velocity)) > 0.0f) {
        prop->position = hit;
        VEC_INC_BY(prop->velocity, normal, speed);
        VEC_INC(prop->position, prop->velocity);
        VEC_INC_BY(prop->velocity, slide, 0.2);
        VEC_DIVIDE(prop->velocity, 1.2);
        VEC_INC_BY(prop->velocity, normal, speed * 0.6);
        VEC_SCALE(prop->spin, 0.95);
    } else {
        VEC_INC(prop->position, prop->velocity);
        VEC_SCALE(prop->spin, 0.99);
    }

    prop->velocity.y -= gravity * 1.1;
    SPIN(prop);
    if (FELL_OUT(prop))
        prop->flags |= PROP_REMOVE;
}

void prop_upright_update_moving(Prop *prop)
{
    if (vec_length_squared(&prop->velocity) > 0.0001)
        prop_upright_update(prop);
}

void prop_tumble_update_moving(Prop *prop)
{
    if (vec_length_squared(&prop->velocity) > 0.0001)
        prop_tumble_update(prop);
}

void prop_bomb_update(Prop *prop)
{
    if (prop->life <= 0) {
        prop->flags = PROP_REMOVE;
        explosion_create(&prop->position, &prop->velocity, 0.7f);
        blast_create(&prop->position, 12, 50.0f, 70.0f, prop->player);
    } else {
        prop_tumble_update_moving(prop);
    }
}

void prop_mount_update(Prop *prop)
{
    if (prop->parent) {
        prop->position = prop->parent->position;
        ANGLES_COPY(prop->rotation, prop->parent->rotation);
        prop->velocity = prop->parent->velocity;
        prop->spin = prop->parent->spin;
        if (OWNER(prop)->life <= 0)
            prop->life = 0;
    } else {
        prop_wreck_update(prop);
    }

    if (prop->life <= 0) {
        if (prop->parent && prop->parent->kind == ACTOR_ENEMY) {
            if (OWNER(prop)->life > 0) {
                score_enemy_hit(prop->player, prop->parent, OWNER(prop)->parts, OWNER(prop)->life);
                enemy_die(prop->parent);
            }
            prop->wait = 60;
            prop->parent = 0;
            prop->spin.x += random_range(-10, 10) / 200.0;
            prop->spin.z += random_range(-10, 10) / 80.0;
            if (prop->velocity.y < 0.0f)
                prop->velocity.y /= 4.0f;
            prop->velocity.y += 0.2;
        } else {
            if (prop->wait == 3) {
                fragment_burst_create(&prop->position, &prop->velocity, 1.0f);
                score_add(prop->player, SCORE_MOUNT, &prop->position);
            }
            if (--prop->wait <= 0)
                prop->flags = PROP_REMOVE;
        }
    }
}

void prop_gun_mount_update(Prop *prop)
{
    Angles unused;
    Enemy *owner;

    if (prop->parent) {
        owner = OWNER(prop);
        prop->position = owner->position;
        ANGLES_COPY(prop->rotation, prop->parent->rotation);
        prop->velocity = prop->parent->velocity;
        prop->spin = prop->parent->spin;
        if (owner->ai_count2 > GUN_WAIT) {
            Vec gun = GUN_POSITION;

            mat_push_unit();
            translate(&prop->position);
            mat_rotate_yxz(&prop->rotation);
            mat_apply(gun, &gun);
            mat_pop();
            if (player_position.y > gun.y)
                shot_create(&player_position, &gun, &vec_zero, SHOT_PROP_GUN, 0);
            owner->ai_count2 = 0;
        }
        if (owner->life <= 0)
            prop->life = 0;
    } else {
        prop_wreck_update(prop);
    }

    if (prop->life <= 0) {
        if (prop->parent && prop->parent->kind == ACTOR_ENEMY) {
            if (OWNER(prop)->life > 0) {
                score_enemy_hit(prop->player, prop->parent, OWNER(prop)->parts, OWNER(prop)->life);
                enemy_die(prop->parent);
            }
            prop->wait = 60;
            prop->parent = 0;
            prop->spin.x += random_range(-10, 10) / 500.0;
            prop->spin.z += random_range(-10, 10) / 160.0;
        } else {
            if (prop->wait == 3) {
                score_add(prop->player, SCORE_MOUNT, &prop->position);
                fragment_burst_create(&prop->position, &prop->velocity, 1.0f);
            }
            if (--prop->wait <= 0)
                prop->flags = PROP_REMOVE;
        }
    }
}

void prop_gun_mount_draw(Prop *prop)
{
    Angles aim;
    Vec direction = GUN_POSITION;

    mat_push_unit();
    translate(&prop->position);
    mat_rotate_yxz(&prop->rotation);
    mat_apply(direction, &direction);
    mat_pop();
    VEC_SUB(direction, player_position, direction);
    vec_to_angles(&direction, &aim);
    aim.x -= prop->rotation.x;
    aim.y -= prop->rotation.y;

    mat_push_unit();
    TRANSLATE(prop->position);
    mat_rotate_yxz(&prop->rotation);
    model_draw(MODEL_GUN_MOUNT);

    mat_push();
    mat_translate(0.0f, 1.5f, 10.1f);
    if (aim.y)
        mat_rotate_y(aim.y);
    model_draw(MODEL_GUN_BASE);
    mat_pop();

    mat_push();
    mat_translate(0.0f, -4.8f, 12.2f);
    if (aim.y)
        mat_rotate_y(aim.y);
    if (aim.x)
        mat_rotate_x(aim.x);
    model_draw(MODEL_GUN);
    mat_pop();
    mat_pop();
}

void prop_launcher_update(Prop *prop)
{
    if (prop->parent) {
        Enemy *owner = OWNER(prop);

        prop->position = owner->position;
        prop->rotation.y = owner->rotation.y;
        prop->rotation.x = prop->rotation.z = 0;
        if (owner->life <= 0)
            prop->life = 0;
        if (owner->now_mode) {
            Vec target = { 0.0f, 0.0f, 100.0f };
            Vec muzzle = { 0.0f, 21.0f, 7.0f };
            Vec tube = { 0.0f, 0.0f, 40.0f };

            mat_push_unit();
            if (owner->rotation.y)
                mat_rotate_y(owner->rotation.y);
            mat_apply(muzzle, &muzzle);
            if (owner->ai_count2)
                mat_rotate_x(owner->ai_count2);
            mat_apply(tube, &tube);
            VEC_INC(muzzle, tube);
            mat_apply(target, &target);
            VEC_INC(muzzle, owner->position);
            VEC_INC(target, muzzle);
            shot_create(&target, &muzzle, &vec_zero, SHOT_SHELL, 0);
            mat_pop();
        }
    } else {
        prop_wreck_update(prop);
    }

    if (prop->life <= 0) {
        if (prop->parent && prop->parent->kind == ACTOR_ENEMY) {
            if (OWNER(prop)->life > 0) {
                score_enemy_hit(prop->player, prop->parent, OWNER(prop)->parts, OWNER(prop)->life);
                enemy_die(prop->parent);
            }
            prop->wait = 40;
            prop->parent = 0;
            prop->spin.x = random_range(-20, 20) / 2000.0;
            prop->spin.y = random_range(-20, 20) / 1600.0;
            prop->spin.z = random_range(-20, 20) / 2000.0;
            prop->velocity.y = 1.2f;
            prop->velocity.x *= 0.1;
            prop->velocity.z *= 0.1;
            blast_create(&prop->position, 8, 40.0f, 60.0f, prop->player);
            explosion_create(&prop->position, &prop->velocity, 1.0f);
            sound_play(SE_CAR_EXPLOSION);
        } else {
            if (prop->wait == 3) {
                score_add(prop->player, SCORE_LAUNCHER, &prop->position);
                explosion_create(&prop->position, &prop->velocity, 1.0f);
            }
            if (--prop->wait <= 0)
                prop->flags = PROP_REMOVE;
        }
    }
}

void prop_launcher_draw(Prop *prop)
{
    mat_push_unit();
    translate(&prop->position);
    if (!prop->parent)
        mat_rotate_yxz(&prop->rotation);
    model_draw(MODEL_LAUNCHER_FOOT);
    if (prop->rotation.y)
        mat_rotate_y(prop->rotation.y);
    model_draw(MODEL_LAUNCHER_BASE);
    mat_translate(0.0f, 21.0f, 7.0f);
    if (prop->parent) {
        if (OWNER(prop)->ai_count2)
            mat_rotate_x(OWNER(prop)->ai_count2);
    }
    model_draw(MODEL_LAUNCHER_TUBE);
    mat_pop();
}

void prop_held_update(Prop *prop)
{
    if (prop->parent) {
        Enemy *owner = OWNER(prop);

        TRACE;
        if (owner->life > 0) {
            Vec grip = { -5.5418f, 0.6961f, -2.2896f };

            mat_push_empty();
            mat_load(&owner->parts[PART_RIGHT_HAND].matrix);
            mat_apply(grip, &prop->position);
            mat_pop();
        } else {
            prop->life -= 2;
            prop_tumble_update(prop);
        }
    } else {
        prop_tumble_update(prop);
    }

    if (prop->life <= 0) {
        prop_debris_create(&prop->position);
        prop_debris_create(&prop->position);
        prop_debris_create(&prop->position);
        prop->flags |= PROP_REMOVE;
    } else if (prop->life < prop->last_life) {
        prop_debris_create(&prop->position);
    }
}

void prop_held_draw(Prop *prop)
{
    if (prop->parent && OWNER(prop)->life > 0) {
        mat_push_empty();
        mat_load(&OWNER(prop)->parts[PART_RIGHT_HAND].matrix);
        mat_translate(-5.5418f, 0.6961f, -2.2896f);
        model_draw(prop->model);
    } else {
        prop_model_draw(prop);
    }
}

void prop_list_init(void)
{
    prop_list = 0;
}

void prop_list_add(Prop *prop)
{
    if (!prop_list) {
        prop->newer = prop->older = 0;
        prop_list = prop;
    } else {
        prop->older = prop_list;
        prop_list->newer = prop;
        prop->newer = 0;
        prop_list = prop;
    }
}

void prop_list_remove(Prop *prop)
{
    if (prop) {
        message_send(prop->id | MESSAGE_FOR_CHILDREN, MESSAGE_DELETE, 0);
        if (prop_list == prop) {
            prop_list = prop->older;
            if (prop_list)
                prop_list->newer = 0;
        } else {
            prop->newer->older = prop->older;
            if (prop->older)
                prop->older->newer = prop->newer;
        }
    }
}

Prop *prop_find(s32 id)
{
    Prop *prop;

    for (prop = prop_list; prop; prop = prop->older) {
        if (prop->id == id)
            return prop;
    }
    return 0;
}

void prop_message_send_all(s32 code)
{
    Prop *prop;

    for (prop = prop_list; prop; prop = prop->older)
        message_send(prop->id, code, 0);
}

void prop_run(Prop *prop)
{
    Command *command;

    if (!(KIND(prop).flags & PROP_DRAW_ALWAYS)) {
        if (KIND(prop).flags & PROP_DRAW_FAR) {
            if (vec_distance_squared(&prop->position, &camera.position) > HIDE_DISTANCE_SQUARED_FAR)
                prop->flags |= PROP_HIDDEN;
            else
                prop->flags &= ~PROP_HIDDEN;
        } else {
            if (vec_distance_squared(&prop->position, &camera.position) > HIDE_DISTANCE_SQUARED)
                prop->flags |= PROP_HIDDEN;
            else
                prop->flags &= ~PROP_HIDDEN;
        }
    }

    if ((game_flags & GAME_END_PROPS) || (prop->flags & PROP_REMOVE)) {
        if (KIND(prop).end)
            KIND(prop).end(prop);
        prop_list_remove(prop);
        task_delete(prop);
        return;
    }
    if (game_flags & GAME_HIDE_PROPS)
        return;

    for (command = message_find(prop->id, prop->parent->id); command; command = message_find_next()) {
        switch (command->code) {
        case MESSAGE_DELETE:
            if (KIND(prop).end)
                KIND(prop).end(prop);
            prop_list_remove(prop);
            task_delete(prop);
            return;
        case MESSAGE_HIDE:
            prop->flags |= PROP_HIDDEN;
            break;
        case MESSAGE_SHOW:
            prop->flags &= ~PROP_HIDDEN;
            break;
        case MESSAGE_SET_PARENT:
            prop->parent = actor_find(command->arg.value);
            break;
        }
    }
    if (prop->flags & PROP_HIDDEN)
        return;

    if (!(game_flags & GAME_STOP_PROPS)) {
        if (prop->update)
            prop->update(prop);
        prop->last_life = prop->life;
        if (prop->radius >= 0.0f) {
            mat_push_unit();
            TRANSLATE(prop->position);
            mat_rotate_yxz(&prop->rotation);
            mat_apply(KIND(prop).center, &prop->center);
            if (prop->radius2 >= 0.0f)
                mat_apply(KIND(prop).center2, &prop->center2);
            mat_pop();
        }
    }
    if (prop->draw)
        prop->draw(prop);
}

Prop *prop_create(f32 x, f32 y, f32 z, s32 turn_x, s32 turn_y, s32 turn_z, Actor *owner, s32 type)
{
    Vec unused_1, normal, slide, unused_2, unused_3;
    Prop *prop;
    f32 fall;

    prop = task_create_before(sizeof(Prop), prop_run, civilian_task_place);
    if (prop) {
        prop->kind = ACTOR_PROP;
        prop->id = actor_new_id();
        prop->flags = 0;
        prop->type = type;
        prop->model = KIND(prop).model;
        prop->state = 0;
        prop->life = KIND(prop).life;
        prop->weapon = 0;
        prop->wait = 0;
        prop->player = -1;
        prop->update = KIND(prop).update;
        prop->draw = KIND(prop).draw;
        prop->position.x = x;
        prop->position.y = y;
        prop->position.z = z;
        prop->rotation.x = turn_x;
        prop->rotation.y = turn_y;
        prop->rotation.z = turn_z;
        prop->velocity = vec_zero;
        prop->center = prop->position;
        prop->radius = KIND(prop).radius;
        prop->center2 = prop->position;
        prop->radius2 = KIND(prop).radius2;
        prop->last_life = prop->life;
        prop->unused_1 = prop->unused_2 = 0;

        if (owner) {
            mat_push_unit();
            TRANSLATE(owner->position);
            mat_rotate_yxz(&owner->rotation);
            mat_apply(prop->position, &prop->position);
            prop->rotation.x = turn_x + owner->rotation.x;
            prop->rotation.y = turn_y + owner->rotation.y;
            prop->rotation.z = turn_z + owner->rotation.z;
            mat_pop();

            prop->position.y += 30.0f;
            fall = ground_below(&prop->position, -60.0f, 14, &normal, &slide);
            if (fall < 0.0f) {
                prop->position.y += -60.0f - fall + KIND(prop).height;
                prop->velocity = slide;
            } else {
                prop->position.y += KIND(prop).height + -30.0f;
                prop->velocity = owner->velocity;
            }
            prop->parent = owner;
        } else {
            prop->parent = 0;
        }

        prop->spin = vec_zero;
        prop_list_add(prop);
        if (KIND(prop).start)
            KIND(prop).start(prop);
        return prop;
    }
    return 0;
}

s32 prop_create_id(f32 x, f32 y, f32 z, s32 turn_x, s32 turn_y, s32 turn_z, Actor *owner, s32 type)
{
    Prop *prop = prop_create(x, y, z, turn_x, turn_y, turn_z, owner, type);

    if (prop)
        return prop->id;
    return 0;
}

/* A negative frame of the part is the id of a person in the hand of the enemy. */
s32 prop_create_from_part(Part *part, Enemy *owner, s32 age)
{
    Vec unused_1, unused_2, unused_3, unused_4, unused_5;
    Prop *prop;

    if (part->weapon >= 0) {
        if (part->held < 0) {
            message_send(-part->held, MESSAGE_POP_MODE, 0);
            message_send(-part->held, MESSAGE_PUSH_MODE, sizeof(s32))->value = CIVILIAN_FREED;
            part->weapon = -1;
            enemy_weapon_choose(owner);
            return -part->held;
        }

        score_enemy_combo_grow(owner);
        prop = task_create_before(sizeof(Prop), prop_run, civilian_task_place);
        if (prop) {
            prop->kind = ACTOR_PROP;
            prop->id = actor_new_id();
            prop->flags = 0;
            prop->type = part->held;
            if (prop->type == PROP_ENEMY_PART)
                prop->parent = (Actor *)owner;
            else
                prop->parent = 0;
            prop->model = part->weapon_model;
            prop->player = owner->last_player;
            prop->state = 0;
            prop->life = KIND(prop).life - age;
            prop->weapon = part->weapon;
            prop->wait = 0;
            prop->update = KIND(prop).update;
            prop->draw = KIND(prop).draw;
            prop->position = part->pos;
            prop->velocity = part->speed;
            if (prop->velocity.y < 0.0f)
                prop->velocity.y = 0.0f;
            prop->velocity.x += random_range(-32, 32) / 48.0;
            prop->velocity.y += random_range(24, 40) / 48.0;
            prop->velocity.z += random_range(-32, 32) / 48.0;
            ANGLES_COPY(prop->rotation, owner->rotation);
            prop->spin = part->twist;
            prop->spin.x += random_range(-100, 100) / 800.0;
            prop->spin.y += random_range(-100, 100) / 800.0;
            prop->spin.z += random_range(-100, 100) / 800.0;
            prop->center = prop->position;
            prop->radius = KIND(prop).radius;
            prop->center2 = prop->position;
            prop->radius2 = KIND(prop).radius2;
            prop->last_life = prop->life;
            prop->unused_1 = prop->unused_2 = 0;
            prop_list_add(prop);

            score_add_prop_silent(prop->player, prop);
            part->weapon = -1;
            enemy_weapon_choose(owner);
            return prop->id;
        }
    }
    return 0;
}

void prop_create_test(f32 x, f32 y, f32 z, s32 turn_x, s32 turn_y, s32 turn_z, Actor *owner)
{
    Vec unused_1, unused_2, unused_3, unused_4, unused_5;

    prop_create_id(x, y, z, turn_x, turn_y, turn_z, owner, PROP_TEST);
}

void prop_editor_run(void)
{
    Vec side = { 1.0f, 0.0f, 0.0f };
    Vec ahead = { 0.0f, 0.0f, 1.0f };
    f32 step = 1.0f;
    s32 held = pads[1].held;
    s32 pressed = pads[0].pressed;
    s32 index;
    Prop *prop;
    Vec position;

    index = 0;
    for (prop = prop_list; prop && index != prop_editor_index; index++) {
        if (!prop->older) {
            prop_editor_index = index;
            break;
        }
        prop = prop->older;
    }

    mat_push_unit();
    if (camera.rotation.y)
        mat_rotate_y(camera.rotation.y);
    mat_apply(side, &side);
    mat_apply(ahead, &ahead);
    mat_pop();

    if (prop) {
        prop_editor_id = prop->id;
        if (held & EDITOR_AHEAD)
            VEC_INC(prop->position, ahead);
        if (held & EDITOR_BACK)
            VEC_DEC(prop->position, ahead);
        if (held & EDITOR_LEFT)
            VEC_INC(prop->position, side);
        if (held & EDITOR_RIGHT)
            VEC_DEC(prop->position, side);
        if (held & EDITOR_UP)
            prop->position.y += step;
        if (held & EDITOR_DOWN)
            prop->position.y -= step;
    } else {
        prop_editor_id = 0;
    }

    if (pressed & EDITOR_CREATE) {
        position = camera.position;
        VEC_INC_BY(position, ahead, 30.0f);
        prop_create_test(position.x, position.y, position.z, 0, 0, 0, 0);
        prop_editor_index = 0;
    }
    if (pressed & EDITOR_NEXT)
        prop_editor_index++;
    if (pressed & EDITOR_PREVIOUS) {
        prop_editor_index--;
        if (prop_editor_index < 0)
            prop_editor_index = 0;
    }
}
