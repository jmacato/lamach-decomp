#include "translate.h"
#include "fast_sqrt.h"
#include "camera.h"
#include "shot.h"
#include "task.h"
#include "game.h"
#include "ai.h"
#include "draw.h"
#include "effect.h"
#include "ground.h"
#include "player.h"
#include "sound.h"
#include "vector.h"
#include "matrix.h"

#define FIRE_MODEL 884

/* The angle of the open wings of a winged shot. */
#define WING_OPEN DEGREES(50)

/* A shot is heard when it is as near as this. */
#define SOUND_DISTANCE 60.0f

/* Frames that a shot needs to get to its full speed. */
#define START_FRAMES 15

/* Frames that a shot lives. */
#define LIFE 180
#define LIFE_PASSED 90

typedef struct {
    f32 speed;
    f32 turn;
    f32 drift;
    s16 pitch;
    s16 model_count;
    const s32 *models;
    u32 flame_count;
    const s32 *flames;
    s16 health;
    f32 radius;
} ShotType;

typedef struct {
    Task task;
    s32 polygon;
    Matrix matrix;
    s16 frame;
    s16 timer;
    s16 delay;
} Beam;

typedef struct {
    Task task;
    Vec position;
    u8 unused[12];
    Angles rotation;
    u16 state;
} Marker;

#define VEC_DEC_BY(out, k, a) (out).x -= (k) * (a).x, (out).y -= (k) * (a).y, (out).z -= (k) * (a).z

#define VEC_TURN(out, vector, angle) do { \
    mat_push_unit(); \
    yaw((angle).y); \
    pitch((angle).x); \
    mat_apply(vector, out); \
    mat_pop(); \
} while (0)

static __inline__ void pitch(s32 angle)
{
    if (angle)
        mat_rotate_x(angle);
}

static __inline__ void yaw(s32 angle)
{
    if (angle)
        mat_rotate_y(angle);
}

static __inline__ void roll(s32 angle)
{
    if (angle)
        mat_rotate_z(angle);
}

void shot_list_init(void)
{
    shot_list = 0;
}

void shot_link(Shot *shot)
{
    if (shot_list == 0) {
        shot->older = 0;
        shot->newer = 0;
        shot_list = shot;
        return;
    }
    shot->older = shot_list;
    shot_list->newer = shot;
    shot->newer = 0;
    shot_list = shot;
}

void shot_unlink(Shot *shot)
{
    if (shot == 0)
        return;
    if (shot_list == shot) {
        shot_list = shot->older;
        if (shot_list)
            shot_list->newer = 0;
        return;
    }
    shot->newer->older = shot->older;
    if (shot->older)
        shot->older->newer = shot->newer;
}

const s32 shot_missile_models[2] = {
    4465, 4467,
};
const s32 shot_twin_models[2] = {
    3583, 3584,
};
const s32 shot_shell_models[2] = {
    3589, 3588,
};
const s32 shot_spin_models[2] = {
    1357, 1356,
};
const s32 shot_wing_models[4] = {
    2146, 2148, 2149, 2150,
};
const s32 shot_small_models[2] = {
    3586, 3586,
};
const s32 shot_fire_models[1] = {
    FIRE_MODEL,
};
const s32 shot_flame_models[10] = {
    3573, 3574, 3575, 3576, 3577, 3578, 3579, 3580, 3581, 3582,
};
const ShotType shot_types[] = {
    { 0.0f, 1.0f, 1.0f, 0, 0, 0, 0, 0, 0, 0.0f },
    { 6.0f, 0.15f, 1.0f, 128, 2, shot_missile_models, 10, shot_flame_models, 1, 5.76f },
    { 3.0f, 0.5f, 1.0f, 128, 2, shot_twin_models, 10, shot_flame_models, 1, 9.0f },
    { 8.0f, 0.1f, 1.0f, 128, 2, shot_shell_models, 10, shot_flame_models, 1, 5.76f },
    { 4.0f, 0.2f, 1.0f, 128, 2, shot_missile_models, 10, shot_flame_models, 1, 5.76f },
    { 4.5f, 0.6f, 1.0f, 128, 2, shot_missile_models, 10, shot_flame_models, 1, 5.76f },
    { 24.0f, 0.8f, 1.0f, 128, 2, shot_twin_models, 10, shot_flame_models, 1, 5.76f },
    { 4.0f, 0.5f, 1.0f, 128, 2, shot_spin_models, 10, shot_flame_models, 1, 5.76f },
    { 2.6f, 0.8f, 1.0f, 128, 4, shot_wing_models, 10, shot_flame_models, 1, 5.76f },
    { 8.0f, 0.1f, 1.0f, 128, 2, shot_small_models, 10, shot_flame_models, 1, 5.76f },
    { 24.0f, 1.0f, 1.0f, 128, 1, shot_fire_models, 10, shot_flame_models, 10, 5.76f },
    { 8.0f, 0.5f, 1.3f, 128, 2, shot_missile_models, 10, shot_flame_models, 1, 10.24f },
    { 8.0f, 0.05f, 1.0f, 128, 2, shot_shell_models, 10, shot_flame_models, 1, 5.76f },
    { 3.0f, 0.3f, 1.0f, 128, 2, shot_small_models, 10, shot_flame_models, 1, 5.76f },
    { 9.0f, 0.8f, 1.0f, 128, 2, shot_missile_models, 10, shot_flame_models, 1, 5.76f },
};

void gun_beam_run(Beam *beam)
{
    static const s32 gun_beam_polygons[16] = {
        5941, 5942, 5943, 5944, 5945, 5946, 5947, 5948,
        5949, 5950, 5951, 5952, 5953, 5954, 5955, 5956
    };

    if ((game_flags & GAME_END_EFFECTS) || beam->frame < 0 || beam->frame > 15) {
        model_node_free(beam->polygon);
        task_delete(beam);
    } else {
        model_node_draw(gun_beam_polygons[beam->frame], beam->polygon);
        if (!(game_flags & GAME_STOP_SHOTS) && ++beam->timer > beam->delay) {
            beam->timer = 0;
            beam->frame++;
        }
    }
}

void gun_beam_create(const Vec *from, Vec *direction)
{
    s32 polygon;
    Beam *beam;
    Angles angle;
    Vec middle;

    polygon = model_node_alloc();
    if (polygon >= 0) {
        beam = task_create_before(sizeof(Beam), gun_beam_run, effect_layer_task);
        if (beam) {
            vec_to_angles(direction, &angle);
            middle = *from;
            middle.x += direction->x / 2.0f;
            middle.y += direction->y / 2.0f;
            middle.z += direction->z / 2.0f;
            mat_push_empty();
            mat_load(mat_make_translation(middle.x, middle.y, middle.z));
            yaw(angle.y);
            pitch(angle.x);
            mat_scale(2.0f, 2.0f, vec_length(direction) / 8.0f);
            beam->polygon = polygon;
            mat_store(&beam->matrix);
            model_node_set_matrix(beam->polygon, 0);
            mat_pop();
            beam->frame = 0;
            beam->timer = 0;
            beam->delay = 1;
        } else {
            model_node_free(polygon);
        }
    }
}

void marker_run(Marker *marker)
{
    task_delete(marker);
}

void marker_create(const Vec *position, const Angles *rotation)
{
    Marker *marker = (Marker *)task_create_last(sizeof(Marker), marker_run);

    if (marker) {
        marker->rotation.x = rotation->x;
        marker->rotation.y = rotation->y;
        marker->rotation.z = rotation->z;
        marker->position = *position;
        marker->state = 0;
    }
}

static __inline__ void draw_flame(Shot *shot, const f32 *distance)
{
    f32 size;

    if (shot_types[shot->type].flame_count) {
        size = (*distance + 400.0f) / 150.0f;
        if (shot->age <= START_FRAMES)
            size *= 2.0;
        mat_translate(0.0f, 0.0f, -15.0f);
        mat_scale(size, size, 2.0f);
        model_draw(shot_types[shot->type].flames[shot->age % shot_types[shot->type].flame_count]);
    }
}

void shot_spin_draw(Shot *shot, const f32 *distance)
{
    mat_push_unit();
    TRANSLATE(shot->position);
    yaw(shot->trail[7].y);
    pitch(shot->trail[7].x + 1024);
    model_draw(shot_types[shot->type].models[1]);
    roll(-shot->age * 2048);
    model_draw(shot_types[shot->type].models[0]);
    draw_flame(shot, distance);
    mat_pop();
}

const s32 shot_fire_start_models[8] = { 868, 869, 870, 871, 872, 873, 874, 875 };
const s32 shot_fire_loop_models[8] = { 876, 877, 878, 879, 880, 881, 882, 883 };

void shot_fire_draw(Shot *shot, const f32 *distance)
{
    Vec direction;
    f32 size;

    mat_push_unit();
    TRANSLATE(shot->position);
    VEC_SUB(direction, player_position, shot->position);
    mat_face_inverse(-direction.x, -direction.y, direction.z);
    mat_rotate_y(DEGREES(180));
    size = shot->age * 0.05 + 1.0;
    mat_scale(size, size, 1.0f);
    model_draw(shot_types[shot->type].models[0]);
    if (shot->age < 8)
        model_draw(shot_fire_start_models[shot->age]);
    else
        model_draw(shot_fire_loop_models[shot->age % 8]);
    model_draw(FIRE_MODEL);
    mat_pop();
}

static __inline__ void draw_wing(Shot *shot)
{
    pitch(shot->wing);
    model_draw(shot_types[shot->type].models[1]);
}

void shot_wing_draw(Shot *shot, const f32 *distance)
{
    mat_push_unit();
    TRANSLATE(shot->position);
    yaw(shot->trail[7].y);
    pitch(shot->trail[7].x + 1024);
    roll(shot->age * 512);
    model_draw(shot_types[shot->type].models[0]);
    if (shot->position.y > 100.0) {
        if (shot->wing < WING_OPEN - 256)
            shot->wing += 96;
        else
            shot->wing = WING_OPEN;
    }

    mat_push();
    draw_wing(shot);
    mat_pop();
    mat_push();
    mat_rotate_z(DEGREES(120));
    draw_wing(shot);
    mat_pop();
    mat_push();
    mat_rotate_z(0x10000 - DEGREES(120));
    draw_wing(shot);
    mat_pop();

    draw_flame(shot, distance);
    mat_pop();
}

void shot_run(Shot *shot)
{
    Vec end, direction, step, normal;
    Angles turn;
    Vec move;
    f32 distance, speed, rate, time;
    Vehicle *wall;
    s32 i;

    if (shot->type == SHOT_WINGED) {
        if (shot->position.y < shot->limit) {
            if (!(game_flags & GAME_STOP_SHOTS)) {
                shot->position.y += 1.8;
                shot->position.x += player_velocity.x;
                shot->position.z += player_velocity.z;
                shot->age++;
                if (shot->position.y > SEA_HEIGHT && shot->position.y <= SEA_HEIGHT + 1.8) {
                    move = shot->position;
                    move.y = SEA_HEIGHT;
                    flipbook_create(&move, &vec_zero, &vec_zero, FLIPBOOK_WATER_LEAVE_SPLASH, 1.0f);
                    sound_play(SE_WATER_LEAVE);
                }
            }
            distance = vec_distance(&player_position, &shot->position);
            shot_wing_draw(shot, &distance);
            return;
        }
        shot->limit = -100.0f;
    }

    if (shot->burst) {
        {
            Matrix matrix;
            Vec force;
            f32 scale;

            move = camera.position;
            VEC_DEC(move, shot->position);
            scale = FAST_SQRT(VEC_DOT(move, move)) / 500.0;
            mat_push_unit();
            TRANSLATE(shot->position);
            yaw(shot->trail[7].y);
            pitch(shot->trail[7].x);
            roll(shot->age * 512);
            mat_scale(scale + 2.0, scale + 2.0, scale + 2.0);
            mat_store(&matrix);
            mat_pop();
            force = player_velocity;
            VEC_SCALE(force, 0.85);
            flipbook_create_at(&matrix, &force, FLIPBOOK_MISSILE_BURST);
        }
        shot->life = 0;
    }

    if (!(game_flags & GAME_END_SHOTS) && shot->life > 0) {
        distance = vec_distance(&player_position, &shot->position);
        if (shot->distance > SOUND_DISTANCE && distance <= SOUND_DISTANCE)
            sound_play(SE_MISSILE_PASS);
        shot->distance = distance;
        if (!(game_flags & GAME_STOP_SHOTS)) {
            shot->life--;
            shot->age++;
            if (game_flags & GAME_HIDE_EFFECTS)
                return;
            speed = (distance + 100.0f) / 400.0f;
            if (shot->age <= 7)
                speed /= 8.0f;
            else if (shot->age <= START_FRAMES)
                speed /= (START_FRAMES + 1 - shot->age) * 8.0 / 16.0;

            if (shot->passed == 0 && shot->age > START_FRAMES) {
                if (distance > 8.0f) {
                    VEC_SUB(direction, player_position, shot->position);
                    VEC_DEC(direction, player_velocity);
                    VEC_INC_BY(direction, player_direction, 2.0f);
                    vec_to_angles(direction, &turn);
                    turn.x -= shot->angle.x;
                    turn.y -= shot->angle.y;
                    rate = shot_types[shot->type].turn;
                    turn.x = (s16)turn.x * rate;
                    turn.y = (s16)turn.y * rate;
                    if (turn.y > 256)
                        turn.y = 256;
                    if (turn.y < -256)
                        turn.y = -256;
                    shot->angle.x += turn.x;
                    shot->angle.y += turn.y;
                    direction.x = direction.y = 0.0f;
                    direction.z = speed * shot->speed;
                    VEC_TURN(&shot->velocity, direction, shot->angle);
                }
            } else {
                f32 length = speed * shot->speed;

                direction = vec_unit(&shot->velocity);
                VEC_MUL(shot->velocity, direction, length);
            }

            step = shot->velocity;
            rate = shot_types[shot->type].drift;
            if (camera_path_velocity == 0)
                rate *= 160.0f / (distance + 160.0f);
            if (rate > 1.0f)
                rate = 1.0f;
            VEC_MUL(shot->drift, player_velocity, rate);
            VEC_INC(step, shot->drift);
            if (ground_hit_line(&shot->position, &step, &time, &normal, &wall, FACES_FOR_SHOTS)) {
                VEC_SCALE(step, time);
                end = shot->position;
                VEC_INC(end, step);
                fragment_burst_create_up(&end, 0.7f);
                shot->life = 0;
            }

            if (shot->passed == 0) {
                f32 near = 4.0f;
                Vec view;
                f32 x, part;

                do {
                    view = shot->position;
                    VEC_INC(view, player_velocity);
                    camera_view_point(&view, &view);
                    if (view.z <= 0.0)
                        break;

                    x = view.x / (view.z + 1.0f) * 1.12;
                    if (x < -camera_tan_x || x > camera_tan_x) {
                        shot->passed = 1;
                        break;
                    }
                    x = view.y / (view.z + 1.0f) * 1.12;
                    if (x < -camera_tan_y || x > camera_tan_y) {
                        shot->passed = 1;
                        break;
                    }

                    VEC_SUB(move, step, player_velocity);
                    mat_push_unit();
                    roll(-player_angles.z);
                    pitch(-player_angles.x);
                    yaw(-player_angles.y);
                    mat_apply(move, &move);
                    mat_pop();

                    if (view.z <= near) {
                        shot->passed = 1;
                        break;
                    }
                    if (!(view.z + move.z < near))
                        break;

                    part = (view.z - near) / -move.z;
                    VEC_INC_BY(view, move, part);
                    if (view.y < -1.8f || view.y > 1.8f) {
                        shot->passed = 1;
                        break;
                    }
                    if (view.x < -2.2f || view.x > 2.2f) {
                        shot->passed = 1;
                        break;
                    }

                    VEC_SCALE(step, part);
                    shot->life = 0;
                    if (cling_is_active())
                        break;
                    if (view.x < 0.0f) {
                        player_damage_side(0);
                        break;
                    }
                    player_damage_side(1);
                } while (0);
            }

            VEC_INC(shot->position, step);
            for (i = 7; i > 0; i--) {
                shot->trail[i].x = shot->trail[i - 1].x;
                shot->trail[i].y = shot->trail[i - 1].y;
            }
            shot->trail[0].x = shot->angle.x;
            shot->trail[0].y = shot->angle.y;
        }

        if (shot->type == SHOT_SPIN) {
            shot_spin_draw(shot, &distance);
        } else if (shot->type == SHOT_WINGED) {
            shot_wing_draw(shot, &distance);
        } else if (shot->type == SHOT_FIRE) {
            shot_fire_draw(shot, &distance);
        } else {
            mat_push_unit();
            TRANSLATE(shot->position);
            yaw(shot->trail[7].y);
            pitch(shot->trail[7].x + 1024);
            roll(shot->age * 512);
            if (shot->passed)
                model_draw(shot_types[shot->type].models[1]);
            else
                model_draw(shot_types[shot->type].models[0]);
            draw_flame(shot, &distance);
            mat_pop();
        }
        if (!(game_flags & GAME_END_SHOTS) && shot->life > 0)
            return;
    }
    shot_unlink(shot);
    task_delete(shot);
}

Vec shot_aim(const Vec *target, const Vec *from, f32 speed, s32 index, s32 pitch_up, Angles *turn)
{
    Vec direction;
    s32 angle;
    u32 radius;

    VEC_SUB(direction, *target, *from);
    vec_to_angles(&direction, turn);
    if (index) {
        radius = 768;
        switch (index & 7) {
        case 1:
            angle = DEGREES(-60);
            radius *= 2;
            break;
        case 2:
            angle = DEGREES(60);
            radius *= 2;
            break;
        case 3:
            angle = DEGREES(-120);
            radius *= 2;
            break;
        case 4:
            angle = DEGREES(120);
            radius *= 2;
            break;
        case 5:
            angle = DEGREES(-100);
            radius *= 4;
            break;
        case 6:
            angle = DEGREES(110);
            radius *= 4;
            break;
        case 7:
            angle = DEGREES(-70);
            radius *= 4;
            break;
        case 0:
            angle = DEGREES(70);
            radius *= 4;
            break;
        default:
            angle = 0;
            break;
        }
        turn->x += cos_angle(angle) * radius + pitch_up;
        turn->y += sin_angle(angle) * radius;
        direction.y = direction.x = 0.0f;
        direction.z = 1.0f;
    } else {
        direction.y = direction.x = 0.0f;
        direction.z = 1.0f;
        turn->x += pitch_up;
    }
    VEC_TURN(&direction, direction, *turn);
    VEC_SCALE(direction, speed);
    return direction;
}

void shot_create(const Vec *target, const Vec *from, const Vec *velocity, u32 type, s32 index)
{
    Vec direction;
    Vec aim;
    Shot *shot;
    f32 speed, drift;
    s32 i;

    if (type == 0 || type >= SHOT_TYPES)
        return;
    shot = (Shot *)task_create_last(sizeof(Shot), shot_run);
    if (shot == 0)
        return;
    shot->position = *from;
    shot->type = type;
    VEC_SUB(direction, *target, *from);
    if (index >= 0 && vec_dot(&direction, &player_direction) > 0.0f)
        index = random_range(-8, -1);
    if (index < 0) {
        shot->passed = 1;
        index = -index;
    } else {
        shot->passed = 0;
    }

    shot->health = shot_types[type].health;
    shot->radius = shot_types[type].radius;
    speed = shot_types[type].speed * shot_speed_rate;
    if (active_player_count > 1)
        speed *= 1.36;
    if (shot->passed == 1)
        speed *= 2.0f;
    aim = *target;
    shot->drift = player_velocity;
    shot->distance = vec_distance(&player_position, &shot->position);
    speed *= (shot->distance + 700.0f) / 800.0f;
    shot->velocity = shot_aim(&aim, &shot->position, speed, index, shot_types[shot->type].pitch,
        &shot->angle);
    drift = shot_types[shot->type].drift;
    VEC_DEC_BY(shot->position, drift, player_velocity);
    for (i = 0; i < 8; i++) {
        shot->trail[i].x = shot->angle.x;
        shot->trail[i].y = shot->angle.y;
        shot->trail[i].z = shot->angle.z;
    }
    shot->speed = speed;
    if (shot->passed)
        shot->life = LIFE_PASSED;
    else
        shot->life = LIFE;
    shot->age = 0;
    shot->wing = 0;
    shot->limit = target->y - 2.0;
    shot->burst = 0;
    shot_link(shot);

    if (shot->distance < SOUND_DISTANCE)
        sound_play(SE_MISSILE_PASS);
    switch (type) {
    case SHOT_TWIN:
        sound_play(SE_MISSILE_LAUNCH_2);
        break;
    case SHOT_SHELL:
        sound_play(SE_MISSILE_LAUNCH_3);
        break;
    case SHOT_BOSS:
        sound_play(SE_MISSILE_LAUNCH_4);
        break;
    case SHOT_SPIN:
        sound_play(SE_MISSILE_LAUNCH_7);
        break;
    case SHOT_WINGED:
        sound_play(SE_MISSILE_LAUNCH_8);
        break;
    case SHOT_FIRE:
        sound_play(SE_MISSILE_LAUNCH_10);
        break;
    default:
        sound_play(SE_MISSILE_PASS);
        break;
    }
}
