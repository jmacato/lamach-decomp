#include "translate.h"
#include "enemy.h"
#include "fast_sqrt.h"
#include "vehicle.h"
#include "boss.h"
#include "game.h"
#include "ai.h"
#include "camera.h"
#include "draw.h"
#include "effect.h"
#include "image.h"
#include "player.h"
#include "render.h"
#include "ride.h"
#include "shot.h"
#include "sound.h"
#include "stage.h"
#include "vector.h"

#define VEC_SUBTRACT_SCALED(to, v, k) { (to).x -= (v).x * (k); (to).y -= (v).y * (k); (to).z -= (v).z * (k); }
/* The boss that carries this boss, or the walker in front of it. */
#define PARENT(boss) ((Boss *)(boss)->parent)

/* The motions end at the last frame. */
#define MOTION_END(boss) ((boss)->frame >= (boss)->frames - 1)

/* Turns a boss a quarter of the way to an angle, and leans it into the turn. */
#define TURN_AND_LEAN(boss, turn, steps, rate) \
    { \
        turn.y -= (s16)boss->rotation.y + TO_ANGLE(boss->spin.y) * 16; \
        turn.y = (s16)turn.y / 4; \
        boss->rotation.z = (boss->rotation.z * (steps - 1) - turn.y) / steps; \
        boss->spin.y = -TO_RADIANS(boss->rotation.z) * rate; \
    }

#define GAUGE_WAIT 240
#define GAUGE_FULL 1000

/* The fight with the Yosemite machine. The launchers count it on when they are lost. */
enum {
    YOSEMITE_RISE,
    YOSEMITE_ARMS,
    YOSEMITE_LIFT,
    YOSEMITE_TWO_LAUNCHERS,
    YOSEMITE_ONE_LAUNCHER,
    YOSEMITE_PILOT,
    YOSEMITE_END
};

/* Parts of the Yosemite machine, its arms and its launchers */
enum {
    YOSEMITE_LEFT_LAUNCHER = 2,
    YOSEMITE_RIGHT_LAUNCHER = 3,
    YOSEMITE_LEFT_FLAP = 12,
    YOSEMITE_RIGHT_FLAP = 13,
    YOSEMITE_LEFT_ARM = 14,
    YOSEMITE_RIGHT_ARM = 15,
    ARM_GUN = 4,
    LAUNCHER_DOORS = 6
};

enum { AIRCRAFT_START, AIRCRAFT_GUNS, AIRCRAFT_DRONES, AIRCRAFT_HATCH, AIRCRAFT_FALL };

enum {
    AIRCRAFT_LOWER_HATCH = 6,
    AIRCRAFT_UPPER_HATCH = 7,
    AIRCRAFT_LEFT_BAY = 8,
    AIRCRAFT_RIGHT_BAY = 9,
    AIRCRAFT_LEFT_ENGINE = 10,
    AIRCRAFT_RIGHT_ENGINE = 11,
    AIRCRAFT_LEFT_GUN = 12,
    AIRCRAFT_RIGHT_GUN = 13
};

enum { DRONE_CARRIED, DRONE_FLY, DRONE_ATTACK, DRONE_END };

/* The way of the group of walkers to the player and back */
enum { WALKERS_WAIT, WALKERS_RUN, WALKERS_NEAR, WALKERS_ATTACK, WALKERS_LEAVE, WALKERS_AWAY };

enum {
    WALKER_SHIELDS = 4,
    WALKER_GUN = 9,
    WALKER_BODY = 20
};

enum {
    WALKER_STAND = 1,
    WALKER_WALK = 3,
    WALKER_LAND = 10,
    WALKER_FALL = 11,
    WALKER_TURN_RIGHT = 13,
    WALKER_TURN_LEFT = 15,
    WALKER_GUN_DOWN = 18,
    WALKER_GUN_UP = 21,
    WALKER_GUN_UP_2 = 22,
    WALKER_WALK_RIGHT = 23,
    WALKER_WALK_LEFT = 24,
    WALKER_DIE = 31,
    WALKER_DIE_EARLY = 32
};

/* The left column of doors turns to the left, the right column to the right. */
#define IS_LEFT_DOOR(boss, door) \
    ((boss->type == BOSS_YOSEMITE_LEFT_LAUNCHER && door < 3) \
     || (boss->type == BOSS_YOSEMITE_RIGHT_LAUNCHER && door >= 3))

#define WALKERS_MAX 6

#define MODEL_WALKER_SHADOW 5091
#define MODEL_WALKER_GUN 6429
#define MODEL_WALKER_LINK 6437

/* A walker shows its aim for 30 frames before it shoots. */
#define AIM_AND_SHOOT(boss, begin, shot) \
    { \
        if (boss->attack_time > begin && boss->attack_time <= begin + 30) \
            target_mark_time_draw(&boss->parts[WALKER_GUN].place, begin + 30 - boss->attack_time, 30); \
        if (boss->attack_time == begin + 30) \
            boss_walker_shoot(boss, shot); \
    }

extern s32 boss_gauge_wait;
extern s32 boss_gauge_empty;

extern void camera_shake_up();
extern void fire_trail_create();
extern void boss_blast_create();
extern void boss_blast_create_short();
extern void boss_blast_create_silent();
extern void fire_and_smoke_draw();

static __inline__ void turn_y(s32 angle)
{
    if (angle)
        mat_rotate_y(angle);
}

static __inline__ void look_along(Vec *direction, Angles *turn)
{
    vec_to_angles(direction, turn);
}

static __inline__ void fly_to_goal(Boss *boss)
{
    f32 speed;

    VEC_SUB(boss->delta, boss->goal, boss->position);
    speed = FAST_SQRT(vec_normalize(&boss->delta, &boss->delta));
    if (speed > 10.0f)
        speed = 10.0f;
    boss->velocity.x = (boss->velocity.x * 7.0f + speed * boss->delta.x) / 8.0f;
    boss->velocity.y = (boss->velocity.y * 2.0f + speed * boss->delta.y) / 8.0f;
    boss->velocity.z = (boss->velocity.z * 7.0f + speed * boss->delta.z) / 8.0f;
}

void boss_gauge_reset(void)
{
    boss_gauge_wait = GAUGE_WAIT;
    boss_gauge_empty = GAUGE_FULL;
}

void boss_gauge_start(s32 type)
{
    if (type != BOSS_VEHICLE) {
        boss_gauge_wait = GAUGE_WAIT;
        boss_gauge_empty = GAUGE_FULL;
    }
}

void boss_gauge_reset_wait(s32 wait)
{
    boss_gauge_wait = wait;
    boss_gauge_empty = GAUGE_FULL;
}

void boss_gauge_draw(s32 x, s32 y, s32 width, s32 full_life, s32 life)
{
    if (!(game_flags & GAME_HIDE_ENEMIES)) {
        if (boss_gauge_wait > 0) {
            boss_gauge_wait--;
            return;
        }
        if (boss_gauge_empty > 0) {
            boss_gauge_empty -= GAUGE_FULL / width;
            full_life = full_life * (GAUGE_FULL - boss_gauge_empty) / GAUGE_FULL;
            if (life > full_life)
                life = full_life;
            width = width * (GAUGE_FULL - boss_gauge_empty) / GAUGE_FULL;
        }
        if (!(stage_end_flags & STAGE_DECIDED))
            life_gauge_draw(x, y, width, full_life, life);
    }
}

/* For the other bosses of a group: boss_gauge_draw of the first one runs the times. */
void boss_gauge_draw_next(s32 x, s32 y, s32 width, s32 full_life, s32 life)
{
    if (!(game_flags & GAME_HIDE_ENEMIES) && boss_gauge_wait <= 0) {
        if (boss_gauge_empty > 0) {
            full_life = full_life * (GAUGE_FULL - boss_gauge_empty) / GAUGE_FULL;
            if (life > full_life)
                life = full_life;
            width = width * (GAUGE_FULL - boss_gauge_empty) / GAUGE_FULL;
        }
        if (!(stage_end_flags & STAGE_DECIDED))
            life_gauge_draw(x, y, width, full_life, life);
    }
}

/* A boss without parts that follows a vehicle and has the same life. */
void boss_vehicle_update(Boss *boss)
{
    Actor *parent = boss->parent;

    if (parent && !(parent->flags & ACTOR_REMOVE)) {
        Vehicle *vehicle;

        if (parent->kind != ACTOR_VEHICLE)
            return;
        vehicle = (Vehicle *)parent;
        boss->position = vehicle->position;
        if (boss->life < vehicle->health)
            boss->life = vehicle->health;
        if (boss->life <= vehicle->health)
            return;
        boss->life = vehicle->health;
        boss->player = vehicle->player;
        if (boss->life > 0) {
            score_boss_hit(boss);
            return;
        }
        boss_defeat(boss);
        if (boss->dead_time <= 20)
            return;
    }
    boss->flags |= BOSS_REMOVE;
}

void boss_loop_update(Boss *boss)
{
    if (MOTION_END(boss))
        boss->frame = 0;
}

void boss_targets_draw(Boss *boss)
{
    target_mark_boss_draw(boss);
}

void boss_yosemite_draw(Boss *boss)
{
    if (stage_end_flags & STAGE_DECIDED) {
        sound_play(SE_BOSS_YOSEMITE_1_STOP);
        sound_play(SE_BOSS_YOSEMITE_2_STOP);
    }
    boss_gauge_draw(2, 38, 40, boss_kinds[boss->type].full_life, boss->life);
}

/* The missile falls out of the launcher, starts to fly, opens and shoots twice. */
void boss_yosemite_missile_update(Boss *boss)
{
    Vec from;
    Vec to;

    if (boss->motion == 0) {
        if (++boss->timer == 40) {
            boss->velocity = boss->focus;
            sound_play(SE_BOSS_MISSILE_FLY);
        }
        if (boss->timer > 120) {
            boss_motion_start(boss, 1);
            boss->frame = 8;
            boss->timer = 0;
        }
    } else {
        if (boss->timer++ == 8) {
            from = boss->position;
            to = player_position;
            if (player_safe_time <= 0) {
                VEC_SUBTRACT_SCALED(from, boss->velocity, 12.0f);
                to.y += 10.0f;
                shot_create(&to, &from, &boss->velocity, SHOT_SPIN, 0);
                VEC_INC_BY(from, boss->velocity, 12.0f);
                to.y -= 20.0f;
                shot_create(&to, &from, &boss->velocity, SHOT_SPIN, 0);
            }
            boss->phase = 1;
        }
        if (boss->frame >= boss->frames - 8)
            boss->flags |= BOSS_REMOVE;
    }

    if (boss->state & BOSS_DEAD) {
        boss_blast_create(boss, 2.0);
        boss->flags |= BOSS_REMOVE;
        if (boss->phase == 0) {
            PARENT(boss)->parts[boss->counter].life = 0;
            boss_part_damage(&PARENT(boss)->parts[boss->counter]);
        }
    }
}

/* The motion of the machine and its arms for each step of the attack */
s32 boss_yosemite_motion_numbers[] = {
    0, 3, 4, 5, 6, 7, 8, 9, 10,
};

void boss_yosemite_arm_update(Boss *boss, s32 arm)
{
    Boss *machine = PARENT(boss);
    Vec turn;

    if (machine) {
        if (machine->phase == YOSEMITE_ARMS) {
            boss->step = machine->step;
            if (MOTION_END(boss))
                boss_motion_start(boss, boss_yosemite_motion_numbers[boss->step]);
            if (boss->step > 0 && boss->timer) {
                target_mark_close_draw(&boss->parts[ARM_GUN].place, boss->frame, 50);
                if (boss->frame == 50 || boss->frame == 80 || boss->frame == 105
                    || boss->frame == 125 || boss->frame == 145 || boss->frame == 160) {
                    Vec from;

                    mat_push_empty();
                    mat_load(&boss->parts[ARM_GUN].matrix);
                    mat_translate(0.0f, -50.0f, 0.0f);
                    mat_apply(vec_zero, &from);
                    mat_pop();
                    shot_create(&player_position, from, &boss->velocity, SHOT_BOSS, 0);
                    if (boss->frame == 160)
                        sound_play(SE_BOSS_LAST_SHOT);
                }
            }
        } else if (MOTION_END(boss)) {
            boss_motion_start(boss, 0);
        }

        mat_push_unit();
        translate(&machine->position);
        mat_rotate_yxz(&machine->rotation);
        mat_apply(machine->parts[arm].position, &boss->position);
        mat_pop();
        boss->rotation.x = machine->rotation.x;
        boss->rotation.y = machine->rotation.y;
        boss->rotation.z = machine->rotation.z;
        mat_push_unit();
        mat_rotate_yxz(&machine->rotation);
        mat_rotate_zyx(&machine->parts[arm].rotation);
        mat_to_yxz_radians(0, &turn);
        boss->rotation.x = TO_ANGLE(turn.x);
        boss->rotation.y = TO_ANGLE(turn.y);
        boss->rotation.z = TO_ANGLE(turn.z);
        mat_pop();
    }

    boss->target_rank = -1;
    if ((boss->state & BOSS_DEAD) || (PARENT(boss)->state & BOSS_DEAD)
        || PARENT(boss)->phase > YOSEMITE_ARMS) {
        boss->spin.y = random_range(-10, 10) / 200.0;
        boss_blast_create(boss, 4.0);
        sound_play(SE_BOSS_YOSEMITE_2);
        if (PARENT(boss)->phase <= YOSEMITE_ARMS)
            PARENT(boss)->phase = YOSEMITE_LIFT;
        boss->flags |= BOSS_REMOVE;
    }

    {
        Vec forward = { 0.0f, 0.0f, 1.0f };
        f32 distance;

        mat_push_unit();
        turn_y(machine->rotation.y);
        mat_apply(forward, &forward);
        mat_pop();
        distance = 300 - boss->frame;
        if (distance < 100.0f)
            distance = 100.0f;
        if (((boss->step & 1) && arm == YOSEMITE_RIGHT_ARM)
            || (!(boss->step & 1) && arm == YOSEMITE_LEFT_ARM)) {
            machine->focus = boss->parts[ARM_GUN].place;
            VEC_INC_BY(machine->focus, forward, distance);
        }
    }
}

void boss_yosemite_left_arm_update(Boss *boss)
{
    if (boss->step & 1)
        boss->timer = 0;
    else
        boss->timer = 1;
    boss_yosemite_arm_update(boss, YOSEMITE_LEFT_ARM);
}

void boss_yosemite_right_arm_update(Boss *boss)
{
    if (boss->step & 1)
        boss->timer = 1;
    else
        boss->timer = 0;
    boss_yosemite_arm_update(boss, YOSEMITE_RIGHT_ARM);
}

void boss_yosemite_missile_launch(Boss *boss, s32 door)
{
    Vec place;
    Vec speed = { 0.0f, 0.0f, 3.0f };
    Boss *missile;

    place = boss->parts[door + LAUNCHER_DOORS].place;
    missile = boss_create(place.x, place.y, place.z, boss->rotation.x, boss->rotation.y, boss->rotation.z, 0,
                          BOSS_YOSEMITE_MISSILE);
    missile->parent = (Actor *)boss;
    missile->counter = door;
    mat_push_unit();
    mat_rotate_yxz(&boss->rotation);
    mat_apply(speed, &missile->focus);
    mat_pop();
    sound_play(SE_BOSS_MISSILE_LAUNCH);
}

/* The bits of timer are the doors that open. A door lets its missile go on the way. */
void boss_yosemite_launcher_update(Boss *boss, s32 launcher)
{
    s32 next;
    s32 next_bit;
    s32 count;
    s32 j;
    s32 i;
    Boss *machine;

    next = random_range(0, LAUNCHER_DOORS - 1);
    next_bit = 1 << next;
    count = 0;
    for (j = 0; j < LAUNCHER_DOORS; j++) {
        if (boss->parts[j].life > 0)
            count++;
    }

    if (count == 0) {
        if (boss->life > 0) {
            Vec right = { 1.0f, 0.0f, 0.0f };

            mat_push_unit();
            turn_y(boss->rotation.y);
            mat_apply(right, &right);
            mat_pop();
            boss->life = 0;
            boss_defeat(boss);
            PARENT(boss)->phase++;
            if (launcher == YOSEMITE_LEFT_LAUNCHER) {
                VEC_MUL(boss->velocity, right, -2.0f);
                boss->spin.z = -0.005f;
            } else {
                VEC_MUL(boss->velocity, right, 2.0f);
                boss->spin.z = 0.005f;
            }
            boss->velocity.y = 0.5f;
        }
    }

    if (boss->parent && (PARENT(boss)->phase == YOSEMITE_TWO_LAUNCHERS
                         || PARENT(boss)->phase == YOSEMITE_ONE_LAUNCHER)) {
        s16 wait = boss->counter++;

        if (active_player_count > 1 ? wait > count * 10 + 20 : wait > count * 20 + 20) {
            if (boss->parts[next].life > 0 && boss->parts[next].rotation.y == 0) {
                boss->timer |= next_bit;
                boss->work &= ~next_bit;
                boss->counter = 0;
                sound_play(SE_BOSS_SHOT);
            }
        }
    }

    if (boss->parent) {
        machine = PARENT(boss);
        if (boss->life > 0) {
            Vec turn;

            mat_push_unit();
            mat_translate(machine->position.x, machine->base_height, machine->position.z);
            mat_rotate_yxz(&machine->rotation);
            mat_apply(machine->parts[launcher].position, &boss->position);
            mat_pop();
            mat_push_unit();
            mat_rotate_yxz(&machine->rotation);
            mat_rotate_zyx(&machine->parts[launcher].rotation);
            mat_to_yxz_radians(0, &turn);
            boss->rotation.x = TO_ANGLE(turn.x);
            boss->rotation.y = TO_ANGLE(turn.y);
            boss->rotation.z = TO_ANGLE(turn.z);
            mat_pop();
        } else {
            boss->velocity.x *= 0.98;
            boss->velocity.z *= 0.98;
            boss->velocity.y -= gravity;
        }
        if (machine->phase <= YOSEMITE_ARMS)
            boss->visible = 0;
    }

    boss->target_rank = -1;
    for (i = 0; i < LAUNCHER_DOORS; i++) {
        if (boss->parts[i].life > 0) {
            if ((boss->timer >> i) & 1) {
                if (IS_LEFT_DOOR(boss, i)) {
                    boss->parts[i].rotation.y = (boss->parts[i].rotation.y * 31 + 32768) / 32;
                    if (boss->parts[i].rotation.y > 8192 && !((boss->work >> i) & 1)) {
                        boss_yosemite_missile_launch(boss, i);
                        boss->work |= 1 << i;
                    }
                    if (boss->parts[i].rotation.y > 32512)
                        boss->timer &= ~(1 << i);
                } else {
                    boss->parts[i].rotation.y = (boss->parts[i].rotation.y * 31 - 32768) / 32;
                    if (boss->parts[i].rotation.y < -8192 && !((boss->work >> i) & 1)) {
                        boss_yosemite_missile_launch(boss, i);
                        boss->work |= 1 << i;
                    }
                    if (boss->parts[i].rotation.y < -32512)
                        boss->timer &= ~(1 << i);
                }
            } else {
                boss->parts[i].rotation.y = (s16)boss->parts[i].rotation.y * 0.94;
                if (boss->parts[i].rotation.y > -256 && boss->parts[i].rotation.y < 256)
                    boss->parts[i].rotation.y = 0;
            }
        } else if (IS_LEFT_DOOR(boss, i)) {
            boss->parts[i].rotation.y = 8192;
        } else {
            boss->parts[i].rotation.y = -8192;
        }
    }

    if ((PARENT(boss)->state & BOSS_DEAD) || boss->dead_time > 60) {
        boss_blast_create(boss, 4.0);
        boss->spin.z = random_range(-10, 10) / 300.0;
        boss->flags |= BOSS_REMOVE;
    }
}

void boss_yosemite_left_launcher_update(Boss *boss)
{
    boss_yosemite_launcher_update(boss, YOSEMITE_LEFT_LAUNCHER);
}

void boss_yosemite_right_launcher_update(Boss *boss)
{
    boss_yosemite_launcher_update(boss, YOSEMITE_RIGHT_LAUNCHER);
}

void boss_yosemite_update(Boss *boss)
{
    if (boss->timer == 0) {
        boss->base_height = boss->position.y;
        boss->advance = -250.0f;
    }
    boss->position.y = boss->base_height + boss->advance;
    if (boss->timer < 160) {
        boss->timer++;
    } else if (boss->phase == YOSEMITE_RISE) {
        boss->phase = YOSEMITE_ARMS;
        sound_play(SE_BOSS_YOSEMITE_1);
    }

    if (boss->phase <= YOSEMITE_ARMS) {
        boss->parts[YOSEMITE_LEFT_FLAP].rotation.z = -16384;
        boss->parts[YOSEMITE_RIGHT_FLAP].rotation.z = 16384;
    } else {
        if (boss->parts[YOSEMITE_LEFT_FLAP].rotation.z == -16384)
            sound_play(SE_BOSS_ARMS_OPEN);
        if (boss->parts[YOSEMITE_LEFT_FLAP].rotation.z < 0)
            boss->parts[YOSEMITE_LEFT_FLAP].rotation.z += 64;
        else
            boss->parts[YOSEMITE_LEFT_FLAP].rotation.z = 0;
        if (boss->parts[YOSEMITE_RIGHT_FLAP].rotation.z > 0)
            boss->parts[YOSEMITE_RIGHT_FLAP].rotation.z -= 64;
        else
            boss->parts[YOSEMITE_RIGHT_FLAP].rotation.z = 0;
    }

    if (boss->phase == YOSEMITE_ARMS) {
        if (MOTION_END(boss)) {
            boss->step++;
            if ((u16)boss->step > 8)
                boss->step = 1;
            boss_motion_start(boss, boss_yosemite_motion_numbers[boss->step]);
        }
    } else {
        boss->step = 0;
        sound_play(SE_BOSS_YOSEMITE_1_STOP);
    }
    if (boss->phase <= YOSEMITE_ARMS) {
        if (boss->life < boss_kinds[boss->type].full_life * 0.7) {
            sound_play(SE_BOSS_YOSEMITE_2);
            boss->phase = YOSEMITE_LIFT;
        }
    }
    if (boss->phase > YOSEMITE_ARMS) {
        if (!(boss->advance < 0.0f) || (boss->advance += 0.6) >= 0.0f) {
            boss->advance = 0.0f;
            if (boss->phase <= YOSEMITE_LIFT) {
                sound_play(SE_BOSS_YOSEMITE_2_STOP);
                boss->phase = YOSEMITE_TWO_LAUNCHERS;
                camera_shake_up(50.0f);
                sound_play(SE_BOSS_BREAK_1);
                sound_play(SE_BOSS_BREAK_2);
                sound_play(SE_BOSS_BREAK_3);
            }
        }
    }
    if (boss->phase == YOSEMITE_PILOT) {
        Enemy *pilot = enemy_create(boss->position.x, boss->position.y, boss->position.z,
                                    0, boss->rotation.y, 0, 0, ENEMY_BOSS_GUNNER);

        pilot->parent = (Actor *)boss;
        boss->phase = YOSEMITE_END;
    }

    if (boss->life <= 0)
        boss_defeat(boss);
    if (boss->state & BOSS_DEAD) {
        sound_play(SE_BOSS_YOSEMITE_1_STOP);
        sound_play(SE_BOSS_YOSEMITE_2_STOP);
        if (boss->dead_time > 60) {
            boss_blast_create(boss, 6.0);
            boss->flags |= BOSS_REMOVE;
        }
    }
    if (MOTION_END(boss))
        boss->frame = 0;

    {
        Vec look = boss->position;
        Vec side;
        Vec forward = { 0.0f, 0.0f, 1.0f };

        mat_push_unit();
        turn_y(boss->rotation.y);
        mat_apply(forward, &forward);
        mat_pop();
        switch (boss->phase) {
        case YOSEMITE_RISE:
            VEC_INC_BY(look, forward, 350.0f);
            boss->focus = look;
            ride_move_slow_to(&boss->focus);
            break;
        case YOSEMITE_ARMS:
            VEC_INC_BY(look, forward, 200.0f);
            side = boss->focus;
            VEC_DEC(side, look);
            VEC_INC_BY(look, side, 1.5);
            ride_move_slow_to(&look);
            break;
        case YOSEMITE_TWO_LAUNCHERS:
            VEC_INC_BY(look, forward, 600.0f);
            look.y += 80.0f;
            VEC_INC(boss->focus, look);
            VEC_DIVIDE(boss->focus, 2.0f);
            ride_move_slow_to(&boss->focus);
            break;
        case YOSEMITE_PILOT:
        case YOSEMITE_END:
            VEC_INC_BY(look, forward, 200.0f);
            look.y += 40.0f;
            ride_move_fast_to(&look);
            break;
        }
    }
}

void boss_aircraft_draw(Boss *boss)
{
    boss_gauge_draw(2, 38, 20, boss_kinds[boss->type].full_life, boss->life);
    if (stage_end_flags & STAGE_DECIDED) {
        sound_play(SE_BOSS_FLY_STOP);
        sound_play(SE_BOSS_FLY_2_STOP);
    }
}

void boss_aircraft_engine_update(Boss *boss, s32 engine)
{
    Boss *aircraft;
    Vec place;
    Angles tilt;
    u32 i;

    if (boss->parent) {
        aircraft = PARENT(boss);
        place = aircraft->parts[engine].position;
        mat_push_unit();
        translate(&aircraft->position);
        mat_rotate_yxz(&aircraft->rotation);
        mat_apply(place, &boss->position);
        mat_pop();

        tilt.x = aircraft->spin.y * 16384.0f * 12.0f;
        if (engine == AIRCRAFT_RIGHT_ENGINE)
            tilt.x = -tilt.x;
        {
            Vec side = (Vec){ -sin_angle(aircraft->rotation.y), 0.0f, cos_angle(aircraft->rotation.y) };

            tilt.x -= vec_dot(&side, &aircraft->velocity) * 1024.0f;
        }
        if (tilt.x > 16384)
            tilt.x = 16384;
        tilt.y = tilt.z = 0;
        angles_combine_yxz(&aircraft->rotation, &tilt, &boss->rotation);
        boss->rotation.x = tilt.x;
        if (boss->life > 0)
            boss->timer += aircraft->velocity.y * 256.0f + 4096.0f;
        else
            boss->timer += random_range(512, 1536) + aircraft->velocity.y * 64.0f;
    }

    if (engine == AIRCRAFT_RIGHT_ENGINE) {
        boss->parts[1].twist.y = -boss->timer;
        boss->parts[2].twist.y = boss->timer;
    } else {
        boss->parts[1].twist.y = boss->timer;
        boss->parts[2].twist.y = -boss->timer;
    }
    if (MOTION_END(boss))
        boss->frame = 0;

    if (boss->state & BOSS_DEAD) {
        if (boss->dead_time == 0) {
            boss_blast_create_silent(boss, 4.0);
            for (i = 0; i < boss->part_count; i++) {
                boss->parts[i].life = 0;
                boss_part_damage(&boss->parts[i]);
            }
            player_hits_add(boss->player);
        } else {
            fire_and_smoke_draw(&boss->position, 2.0);
        }
        if (boss->dead_time <= 5) {
            if (engine == AIRCRAFT_LEFT_ENGINE)
                boss->parent->spin.z -= 0.05;
            else
                boss->parent->spin.z += 0.05;
        }
    }
    if (PARENT(boss)->state & BOSS_DEAD) {
        boss_blast_create(boss, 4.0);
        boss->flags |= BOSS_REMOVE;
    }
}

void boss_aircraft_left_engine_update(Boss *boss)
{
    boss->target_rank = -1;
    boss_aircraft_engine_update(boss, AIRCRAFT_LEFT_ENGINE);
}

void boss_aircraft_right_engine_update(Boss *boss)
{
    boss->target_rank = -1;
    boss_aircraft_engine_update(boss, AIRCRAFT_RIGHT_ENGINE);
}

void boss_aircraft_gun_smoke(Boss *boss, s32 gun)
{
    Vec place;

    if (boss->parts[gun].last_life > 0 && boss->parts[gun].life <= 0) {
        mat_push_unit();
        if (gun == AIRCRAFT_LEFT_GUN)
            place.x = -83.4f;
        else
            place.x = 83.4f;
        place.y = 13.0f;
        place.z = -15.0f;
        translate(&boss->position);
        mat_rotate_yxz(&boss->rotation);
        mat_apply(place, &place);
        mat_pop();
        fire_trail_create(&place, &vec_zero, 2.0, 32);
    }
}

void boss_aircraft_update(Boss *boss)
{
    s32 i;
    s32 aims = 0;

    boss->target_rank = 0;
    boss_aircraft_gun_smoke(boss, AIRCRAFT_LEFT_GUN);
    boss_aircraft_gun_smoke(boss, AIRCRAFT_RIGHT_GUN);

    switch (boss->phase) {
    case AIRCRAFT_START:
        sound_play(SE_BOSS_FLY);
        boss->phase = AIRCRAFT_GUNS;
        break;
    case AIRCRAFT_GUNS:
        boss->timer++;
        if (boss->timer > 180) {
            Vec to_player;
            Angles turn;

            aims = 1;
            VEC_SUB(to_player, player_position, boss->position);
            look_along(&to_player, &turn);
            TURN_AND_LEAN(boss, turn, 32, 0.15);
            if (boss->timer > 239) {
                if (boss->parts[AIRCRAFT_LEFT_GUN].life > 0) {
                    if (boss->timer <= 329 || boss->counter > 0) {
                        target_mark_close_draw(&boss->parts[AIRCRAFT_LEFT_GUN].place, boss->timer - 260, 30);
                        if (boss->timer == 270 || boss->timer == 330 || boss->timer == 360) {
                            Vec muzzle = { 0.0f, 0.0f, 35.0f };

                            mat_push_empty();
                            mat_load(&boss->parts[AIRCRAFT_LEFT_GUN].matrix);
                            mat_apply(muzzle, &muzzle);
                            mat_pop();
                            shot_create(&player_position, &muzzle, &boss->velocity, SHOT_BOSS, 0);
                        }
                    }
                }
                if (boss->parts[AIRCRAFT_RIGHT_GUN].life > 0) {
                    if (boss->timer <= 329 || boss->counter > 0) {
                        target_mark_close_draw(&boss->parts[AIRCRAFT_RIGHT_GUN].place, boss->timer - 260, 30);
                        if (boss->timer == 280 || boss->timer == 340 || boss->timer == 370) {
                            Vec muzzle = { 0.0f, 0.0f, 35.0f };

                            mat_load(&boss->parts[AIRCRAFT_RIGHT_GUN].matrix);
                            mat_apply(muzzle, &muzzle);
                            mat_pop();
                            shot_create(&player_position, &muzzle, &boss->velocity, SHOT_BOSS, 0);
                        }
                    }
                }
                if (boss->timer > 370) {
                    boss->counter++;
                    boss->timer = 0;
                }
            }
        } else {
            if (path_target) {
                Vec unused;
                Angles turn;

                look_along(camera_path_target_velocity, &turn);
                TURN_AND_LEAN(boss, turn, 32, 0.2);
            }
        }
        if (path_target == 0) {
            boss->counter = 0;
            boss->timer = 0;
            boss->phase = AIRCRAFT_DRONES;
        } else {
            boss->goal = *path_target;
        }
        break;
    case AIRCRAFT_DRONES:
        boss->timer++;
        if (boss->timer > 150) {
            Vec to_player;
            Angles turn;

            VEC_SUB(to_player, player_position, boss->position);
            look_along(&to_player, &turn);
            turn.x -= boss->rotation.x;
            turn.x = (s16)turn.x / 16;
            TURN_AND_LEAN(boss, turn, 32, 0.2);
            boss->rotation.x += turn.x;
        }
        if (boss->timer == 260) {
            Boss *drone;

            drone = boss_create(0.0f, 0.0f, 0.0f, 0, 0, 0, 0, BOSS_DRONE);
            drone->parent = (Actor *)boss;
            drone->timer = -50;
            drone->formation = 0;
            drone = boss_create(0.0f, 0.0f, 0.0f, 0, 0, 0, 0, BOSS_DRONE);
            drone->parent = (Actor *)boss;
            drone->timer = 10;
            drone->formation = 1;
            sound_play(SE_BOSS_FLY_2);
        } else if (boss->timer > 260) {
            if (boss->timer <= 359) {
                boss->parts[AIRCRAFT_LEFT_BAY].twist.z +=
                    (12288 - boss->parts[AIRCRAFT_LEFT_BAY].twist.z) * 0.03;
                boss->parts[AIRCRAFT_RIGHT_BAY].twist.z +=
                    (-12288 - boss->parts[AIRCRAFT_RIGHT_BAY].twist.z) * 0.03;
            } else if (boss->timer == 360) {
                sound_play(SE_BOSS_FLY_2_STOP);
                sound_play(SE_BOSS_BAY_OPEN);
            }
            if (boss->timer > 540)
                boss->timer = 0;
        } else {
            boss->parts[AIRCRAFT_LEFT_BAY].twist.z *= 0.94;
            boss->parts[AIRCRAFT_RIGHT_BAY].twist.z *= 0.94;
        }
        if (path_target && boss->timer <= 259) {
            boss->timer = 0;
            boss->phase = AIRCRAFT_HATCH;
        }
        boss->rotation.z *= 0.97;
        break;
    case AIRCRAFT_HATCH:
        boss->parts[AIRCRAFT_LEFT_BAY].twist.z *= 0.9;
        boss->parts[AIRCRAFT_RIGHT_BAY].twist.z *= 0.9;
        for (i = 0; i < boss->part_count; i++) {
            if (boss->parts[i].stage == BOSS_PART_BROKEN && (frame_count & 63) == i) {
                debris_create(1, 0, 3, &boss->parts[i].place, &vec_zero, &vec_zero, 16.0f);
            }
        }
        boss->timer++;
        if (boss->timer > 29) {
            if (boss->timer == 90) {
                Vec hatch = { 0.0f, -37.53f, -100.0f };

                if (enemy_count(ENEMY_COUNT_ALIVE) <= 1) {
                    Enemy *enemy;

                    enemy = enemy_create(boss->position.x, boss->position.y, boss->position.z, 0, 0, 0, 0,
                                         ENEMY_BOSS_RIDER);
                    enemy->goal_offset = hatch;
                    enemy->goal_offset.x += 10.0f;
                    enemy->parent = (Actor *)boss;
                    enemy->target_rank = 0;
                    enemy = enemy_create(boss->position.x, boss->position.y, boss->position.z, 0, 0, 0, 0,
                                         ENEMY_BOSS_RIDER);
                    enemy->goal_offset = hatch;
                    enemy->goal_offset.x -= 10.0f;
                    enemy->parent = (Actor *)boss;
                    enemy->target_rank = 0;
                }
                sound_play(SE_BOSS_RELEASE);
            } else if (boss->timer <= 89) {
                boss->parts[AIRCRAFT_LOWER_HATCH].twist.x +=
                    (8192 - boss->parts[AIRCRAFT_LOWER_HATCH].twist.x) * 0.05;
                boss->parts[AIRCRAFT_UPPER_HATCH].twist.x +=
                    (-20480 - boss->parts[AIRCRAFT_UPPER_HATCH].twist.x) * 0.05;
            } else if (boss->timer > 119) {
                if (boss->timer <= 159) {
                    boss->parts[AIRCRAFT_LOWER_HATCH].twist.x *= 0.94;
                    boss->parts[AIRCRAFT_UPPER_HATCH].twist.x *= 0.94;
                } else {
                    boss->timer = 0;
                }
            }
        }
        if (path_target) {
            Vec unused;
            Angles turn;

            boss->goal = *path_target;
            look_along(camera_path_target_velocity, &turn);
            TURN_AND_LEAN(boss, turn, 16, 0.2);
            boss->rotation.x *= 0.95;
        } else {
            boss->phase = AIRCRAFT_FALL;
        }
        break;
    case AIRCRAFT_FALL:
        sound_play(SE_BOSS_FLY_STOP);
        sound_play(SE_BOSS_FLY_2_STOP);
        boss->goal = boss->position;
        VEC_INC_BY(boss->goal, boss->velocity, 10.0f);
        boss->goal.y += 50.0f;
        boss->rotation.x += 96;
        if ((s16)boss->rotation.z < 0)
            boss->rotation.z -= 64;
        else
            boss->rotation.z += 64;
        boss->timer++;
        if (boss->timer > 60) {
            boss->flags |= BOSS_REMOVE;
            boss_blast_create(boss, 6.0);
            ride_drift_start(&boss->center, &boss->velocity);
        }
        break;
    }

    if (aims) {
        s32 gun;

        for (gun = AIRCRAFT_LEFT_GUN; gun <= AIRCRAFT_RIGHT_GUN; gun++) {
            if (boss->parts[gun].life > 0) {
                Vec aim;
                Angles turn;
                s32 pitch, yaw;

                boss->parts[gun].rotation.x = (s16)boss->parts[gun].rotation.x;
                boss->parts[gun].rotation.y = (s16)boss->parts[gun].rotation.y;
                VEC_SUB(aim, boss->eye, boss->parts[gun].place);
                mat_push_unit();
                turn.x = TO_ANGLE(boss->spin.x * 8.0f) + boss->rotation.x;
                turn.y = TO_ANGLE(boss->spin.y * 8.0f) + boss->rotation.y;
                turn.z = TO_ANGLE(boss->spin.z * 8.0f) + boss->rotation.z;
                mat_rotate_yxz_back(&turn);
                mat_apply(aim, &aim);
                mat_pop();
                pitch = (s16)atan2_angle(aim.y, FAST_SQRT(aim.x * aim.x + aim.z * aim.z)) / 2;
                yaw = (s16)atan2_angle(-aim.x, aim.z) / 2;
                boss->parts[gun].rotation.x = (boss->parts[gun].rotation.x * 31 + pitch) / 32;
                boss->parts[gun].rotation.y = (boss->parts[gun].rotation.y * 31 + yaw) / 32;
                boss->parts[gun].rotation.z = 0;
            }
        }
    } else {
        s32 gun;

        for (gun = AIRCRAFT_LEFT_GUN; gun <= AIRCRAFT_RIGHT_GUN; gun++) {
            boss->parts[gun].rotation.x = (s16)boss->parts[gun].rotation.x * 0.94;
            boss->parts[gun].rotation.y = (s16)boss->parts[gun].rotation.y * 0.94;
            boss->parts[gun].rotation.z = 0;
        }
    }

    fly_to_goal(boss);
    if (MOTION_END(boss))
        boss->frame = 0;
    VEC_SCALE(boss->spin, 0.5);
    if (boss->life <= 0 && boss->phase != AIRCRAFT_FALL) {
        boss->phase = AIRCRAFT_FALL;
        boss->timer = 0;
    }
}

void boss_aircraft_follow_path(Boss *boss)
{
    Vec unused;
    Angles turn;

    boss->target_rank = 0;
    if (path_target)
        boss->goal = *path_target;
    look_along(camera_path_target_velocity, &turn);
    TURN_AND_LEAN(boss, turn, 16, 0.2);
    boss->rotation.x *= 0.95;
    fly_to_goal(boss);
    if (MOTION_END(boss))
        boss->frame = 0;
    VEC_SCALE(boss->spin, 0.5);
}

/* Two drones hang in the bays, one at each side. They fly to the player and shoot in a circle. */
void boss_drone_update(Boss *boss)
{
    boss->target_rank = -1;
    if (boss->phase == DRONE_CARRIED) {
        los_angeles_boss_camera_step_back();
        if (boss->parent) {
            Boss *aircraft = PARENT(boss);
            Vec right_bay = { -39.6f, -13.573f, 27.73f };
            Vec left_bay = { 39.6f, -13.573f, 27.73f };

            mat_push_empty();
            if (boss->formation == 0) {
                mat_load(&aircraft->parts[AIRCRAFT_RIGHT_BAY].matrix);
                mat_apply(right_bay, &boss->position);
            } else {
                mat_load(&aircraft->parts[AIRCRAFT_LEFT_BAY].matrix);
                mat_apply(left_bay, &boss->position);
            }
            mat_pop();
            boss->rotation.x = aircraft->rotation.x;
            boss->rotation.y = aircraft->rotation.y;
            boss->rotation.z = aircraft->rotation.z;
            if (MOTION_END(boss))
                boss->frame = 0;
        }
        boss->timer++;
        if (boss->timer > 120) {
            boss->phase = DRONE_FLY;
            boss->timer = 0;
            sound_play(SE_DRONE_RELEASE);
        }
    } else if (boss->phase == DRONE_FLY) {
        Vec way;
        Vec forward = { 0.0f, 0.0f, 1.0f };
        Angles turn;

        los_angeles_boss_camera_step_back();
        if (boss->timer > 8) {
            VEC_SUB(way, player_position, boss->position);
            way.y += 30.0f;
            look_along(&way, &turn);
            turn.x -= boss->rotation.x;
            turn.x = (s16)turn.x / 16;
            turn.y -= boss->rotation.y;
            turn.y = (s16)turn.y / 16;
            boss->rotation.x += turn.x;
            boss->rotation.y += turn.y;
        }
        mat_push_unit();
        mat_rotate_yxz(&boss->rotation);
        mat_apply(forward, &way);
        mat_pop();
        VEC_INC(boss->velocity, way);
        VEC_SCALE(boss->velocity, 0.7);
        VEC_INC(boss->position, boss->velocity);
        boss->timer++;
        if (boss->timer > 16) {
            if (boss->distance < 300.0f) {
                boss->timer = 0;
                boss_motion_start(boss, 1);
                boss->phase = DRONE_ATTACK;
                sound_play(SE_DRONE_ATTACK);
            }
        }
    } else if (boss->phase == DRONE_ATTACK) {
        if (boss->timer <= 5) {
            boss->work++;
            if (boss->work > 4) {
                Vec from;
                Vec to;
                s32 angle;

                boss->work = 0;
                boss->timer++;
                angle = boss->timer * (65536 / 6);
                mat_push_unit();
                mat_rotate_yxz(&boss->rotation);
                from.x = cos_angle(angle) * 10.0f;
                from.y = sin_angle(angle) * 10.0f;
                from.z = 0.0f;
                mat_apply(from, &from);
                mat_pop();
                to = player_position;
                VEC_INC_BY(to, from, 14.0f);
                VEC_INC(from, boss->position);
                shot_create(&to, &from, &boss->velocity, SHOT_BOSS, 0);
            }
        }
        boss->velocity.y -= gravity / 2.0f;
        VEC_SCALE(boss->velocity, 0.98);
        VEC_INC(boss->position, boss->velocity);
        if (boss->frame * 2 < boss->frames)
            los_angeles_boss_camera_step_back();
        if (boss->frame * 4 >= boss->frames)
            boss->rotation.x += 128;
        if (MOTION_END(boss))
            boss->phase = DRONE_END;
    } else {
        boss->flags |= BOSS_REMOVE;
    }

    if (boss->life <= 0) {
        boss_blast_create(boss, 4.0);
        boss->flags |= BOSS_REMOVE;
    }
}

void boss_walker_gauge_draw(Boss *boss)
{
    if (boss->place == 0)
        boss_gauge_draw(1, 38, 10, boss_kinds[boss->type].full_life, boss->life);
    else
        boss_gauge_draw_next(boss->place * 12 + 1, 38, 10, boss_kinds[boss->type].full_life, boss->life);
}

/* The beam between a walker and the one in front of it */
void boss_walker_link_draw(Boss *boss)
{
    if (boss->parent && boss->mode != BOSS_MODE_WALKER_READY && boss->mode != BOSS_MODE_WALKER_FALL
        && !(boss->state & BOSS_DEAD)) {
        Vec end = { -10.66f, 16.8f, -12.4f };
        Boss *front = PARENT(boss);
        Vec from;
        Vec middle;
        Angles turn;
        f32 length;

        mat_push_empty();
        mat_load(&boss->parts[WALKER_BODY].matrix);
        mat_apply(end, &middle);
        mat_load(&front->parts[WALKER_BODY].matrix);
        mat_apply(end, &from);
        mat_pop();
        VEC_INC(middle, from);
        VEC_DIVIDE(middle, 2.0f);
        VEC_DEC(from, middle);
        length = vec_length(&from) / 5.0f;
        vec_aim_angles(&from, &turn);
        mat_push_unit();
        translate(&middle);
        mat_rotate_zyx(&turn);
        mat_scale(2.0f, 2.0f, length);
        model_draw_always(MODEL_WALKER_LINK);
        mat_pop();
    }
}

const s32 boss_walker_spare_models[] = {
    6370, 6371, 6372, 6373, 6374, 6375, 6376, 6377, 6378, 6380, 6380, 6381, 6382, 6383, 6384, 6385,
    6386, 6387, 6388, 6389, 6390,
};

void boss_walker_shadow_draw(Boss *boss)
{
    Matrix *ground;

    mat_push();
    mat_unit();
    ground = mat_current();
    ground->turn[1] = ground->turn[4] = ground->turn[7] = 0.0f;
    ground->pos.y = 0.1f;
    translate(&boss->position);
    mat_rotate_yxz(&boss->rotation);
    model_draw(MODEL_WALKER_SHADOW);
    mat_pop();
}

void boss_walker_draw(Boss *boss)
{
    Vec offset;

    boss_walker_link_draw(boss);
    boss_walker_gauge_draw(boss);
    boss_walker_shadow_draw(boss);

    mat_push_empty();
    mat_load(&boss->parts[WALKER_BODY].matrix);
    offset = boss->parts[WALKER_GUN].position;
    VEC_DEC(offset, boss->parts[WALKER_BODY].position);
    translate(&offset);
    if (boss->work)
        mat_rotate_x(boss->work);
    model_draw_prop(MODEL_WALKER_GUN);
    mat_pop();
}

void boss_walker_shoot(Boss *boss, s32 shot)
{
    Vec from;
    Vec to;

    mat_push_empty();
    mat_load(&boss->parts[WALKER_BODY].matrix);
    from = boss->parts[WALKER_GUN].position;
    VEC_DEC(from, boss->parts[WALKER_BODY].position);
    translate(&from);
    mat_apply(vec_zero, &from);
    mat_pop();
    to = player_position;
    VEC_INC_BY(to, player_velocity, 10.0f);
    if (player_safe_time <= 0)
        shot_create(&to, &from, &boss->velocity, shot, 0);
}

void boss_walker_gun_aim(Boss *boss, s32 aims)
{
    if (aims) {
        Vec aim;
        s32 pitch;

        boss->parts[WALKER_BODY].flags = BOSS_PART_AIM_Y;
        boss->parts[WALKER_GUN].flags = BOSS_PART_AIM_Y;
        VEC_SUB(aim, boss->eye, boss->parts[WALKER_BODY].place);
        mat_push_unit();
        mat_rotate_yxz_back(&boss->rotation);
        mat_apply(aim, &aim);
        mat_pop();
        pitch = atan2_angle(aim.y, FAST_SQRT(aim.x * aim.x + aim.z * aim.z));
        boss->work = (boss->work * 7 + pitch) / 8;
    } else {
        boss->parts[WALKER_BODY].flags = BOSS_PART_FREE_Y;
        boss->parts[WALKER_GUN].flags = BOSS_PART_FREE_Y;
        boss->parts[WALKER_BODY].rotation.y = (s16)boss->parts[WALKER_BODY].rotation.y;
        boss->parts[WALKER_BODY].rotation.y *= 0.9;
        boss->parts[WALKER_GUN].rotation.y = boss->parts[WALKER_BODY].rotation.y;
        boss->work *= 0.9;
    }
}

void boss_walker_life_update(Boss *boss)
{
    Boss *front;
    s32 i;
    s32 turn;

    while (boss->parent && PARENT(boss)->life <= 0)
        boss->parent = boss->parent->parent;
    boss->place = 0;
    for (front = PARENT(boss); front; front = PARENT(front))
        boss->place++;
    if (boss->place > WALKERS_MAX - 1)
        boss->place = WALKERS_MAX - 1;

    /* The shields take the damage of their hits. */
    for (i = 0; i < WALKER_SHIELDS; i++) {
        if ((1 << i) & boss->hits) {
            if (boss->life > 0)
                boss->life += boss->parts[i].last_life - boss->parts[i].life;
            if (boss->parts[i].last_life > 0 && boss->parts[i].life <= 0)
                boss->parts[i].radius = -1.0f;
        }
    }

    if (boss->life <= 0) {
        if (boss->motion != WALKER_DIE && boss->motion != WALKER_DIE_EARLY) {
            if (boss->mode == BOSS_MODE_WALKER_READY)
                boss_motion_start(boss, WALKER_DIE_EARLY);
            else
                boss_motion_start(boss, WALKER_DIE);
        }
        boss->mode = BOSS_MODE_WALKER_DEAD;
        if (boss->dead_time == 0) {
            if (boss_count(ENEMY_COUNT_ALIVE) == 0)
                ride_drift_start(&boss->center, &boss->velocity);
            if (boss->dead_time == 0) {
                player_hits_add(boss->player);
                explosion_large_create(&boss->position, 4.0f);
            }
        }
        if (boss->dead_time == 35)
            explosion_large_create(&boss->position, 4.0f);
        if (boss->dead_time > 40) {
            boss->velocity.y += 1.0f;
            boss_blast_create_short(boss, 4.0);
            boss->flags |= BOSS_REMOVE;
        }
    }

    if (vec_length_squared(&boss->velocity) > 1.0f) {
        turn = atan2_angle(-boss->velocity.x, boss->velocity.z) - boss->rotation.y;
        boss->spin.y = TO_RADIANS((s16)turn) / 32.0f;
    } else {
        boss->spin.y *= 0.8;
    }
}

void boss_walker_walk_start(Boss *boss, s32 way)
{
    s32 motion;

    switch (way) {
    case 0:
        motion = WALKER_STAND;
        break;
    case 1:
        motion = WALKER_TURN_RIGHT;
        break;
    case 2:
        motion = WALKER_TURN_LEFT;
        break;
    case 3:
        motion = WALKER_WALK;
        break;
    case 4:
        motion = WALKER_WALK_RIGHT;
        break;
    case 5:
        motion = WALKER_WALK_LEFT;
        break;
    }
    if (boss->motion != motion)
        boss_motion_start(boss, motion);
}

void boss_walker_motion_update(Boss *boss)
{
    s32 way;
    Vec unused;

    if (MOTION_END(boss)) {
        way = 0;
        if (boss->spin.y < -0.001)
            way = 1;
        else if (boss->spin.y > 0.001)
            way = 2;
        if (vec_length_squared(&boss->velocity) > 5.0f)
            way += 3;
    }
    if (boss->step != WALKERS_ATTACK) {
        boss_walker_gun_aim(boss, 0);
        if (MOTION_END(boss)) {
            switch (boss->motion) {
            case WALKER_GUN_UP:
            case WALKER_GUN_UP_2:
                boss_motion_start(boss, WALKER_GUN_DOWN);
                break;
            case WALKER_GUN_DOWN:
                boss_motion_start(boss, WALKER_WALK);
                break;
            default:
                boss_walker_walk_start(boss, way);
                break;
            }
        }
    } else {
        boss_walker_gun_aim(boss, 1);
    }
}

/* The place of each walker in the group: [number of walkers - 1][row][place] */
Vec boss_walker_formations[][5][WALKERS_MAX] = {
#include "assets/00707AA4.inc"
};

void boss_walker_move(Boss *boss)
{
    Vec goal;
    Vec way;
    Vec away;
    Vec push;
    Boss *front;
    f32 speed;

    goal = boss->focus;
    VEC_INC(goal, boss_walker_formations[boss->phase][boss->formation][boss->place]);
    way = goal;
    VEC_DEC(way, boss->position);
    speed = vec_normalize(&way, &way);
    if (speed > 2.0)
        speed = 2.0f;
    way.x = speed * way.x;
    way.y = speed * way.y;
    way.z = speed * way.z;
    way.z += boss->advance;
    VEC_SCALE(boss->velocity, 7.0f);
    VEC_INC(boss->velocity, way);
    VEC_DIVIDE(boss->velocity, 8.0f);

    push = vec_zero;
    for (front = PARENT(boss); front; front = PARENT(front)) {
        if (vec_distance_xz(&boss->position, &front->position) < 55.0f) {
            away = boss->position;
            VEC_DEC(away, front->position);
            away = vec_unit(&away);
            VEC_INC(push, away);
        }
    }
    VEC_INC(boss->velocity, push);
    boss->focus.z += boss->advance;
}

/* When each walker of the group shoots: [number of walkers - 1][place], 0 is never */
s32 boss_walker_shoot_times[][WALKERS_MAX] = {
    { 20, 0, 0, 0, 0, 0 },
    { 100, 30, 0, 0, 0, 0 },
    { 10, 60, 140, 0, 0, 0 },
    { 30, 180, 180, 30, 0, 0 },
    { 30, 0, 0, 90, 150, 0 },
    { 0, 0, 0, 0, 30, 140 },
};

/* A single walker shoots ten times, two walkers four times, three walkers three times, more only twice. */
void boss_walker_attack(Boss *boss)
{
    s32 shot;
    s32 start;

    if (boss->step != WALKERS_ATTACK) {
        return;
    }
    switch (boss->phase) {
    case 2:
    case 4:
        shot = SHOT_NORMAL;
        break;
    case 1:
    case 3:
        shot = SHOT_SHELL;
        break;
    default:
        shot = SHOT_TWIN;
        break;
    }

    boss->attack_time++;
    start = boss_walker_shoot_times[boss->phase][boss->place];
    if (start <= 0) {
        return;
    }
    if (boss->attack_time == start) {
        boss_motion_start(boss, WALKER_GUN_UP);
        sound_play(SE_WALKER_AIM);
    }

    if (boss->phase == 0) {
        if (boss->attack_time > start && boss->attack_time < start + 150) {
            target_mark_time_draw(&boss->parts[WALKER_GUN].place, start + 10 - boss->attack_time, 10);
        }
        if (boss->attack_time == start + 10 || boss->attack_time == start + 25
            || boss->attack_time == start + 40
            || boss->attack_time == start + 55 || boss->attack_time == start + 70
              || boss->attack_time == start + 85
            || boss->attack_time == start + 100 || boss->attack_time == start + 115
              || boss->attack_time == start + 130
            || boss->attack_time == start + 145) {
            boss_walker_shoot(boss, shot);
        }
    } else {
        if (boss->phase <= 1) {
            AIM_AND_SHOOT(boss, start, shot);
        }
        AIM_AND_SHOOT(boss, start + 30, shot);
        if (boss->phase <= 1) {
            AIM_AND_SHOOT(boss, start + 60, shot);
        }
        AIM_AND_SHOOT(boss, start + 90, shot);
        if (boss->phase <= 2) {
            AIM_AND_SHOOT(boss, start + 120, shot);
        }
    }

    if (boss->attack_time == start + 160) {
        boss_motion_start(boss, WALKER_GUN_DOWN);
    }
    if (MOTION_END(boss) && boss->motion == WALKER_GUN_DOWN) {
        boss_motion_start(boss, WALKER_WALK);
    }
}

void boss_walker_leader_update(Boss *boss)
{
    f32 speed;
    s32 others;

    speed = boss->phase == 0 ? 15.0f : 10.0f;
    boss_walker_life_update(boss);

    switch (boss->step) {
    case WALKERS_WAIT:
        if (boss->timer++ > 120) {
            others = boss_count(ENEMY_COUNT_ALL) - 1;
            if (others < 0)
                others = 0;
            if (others >= WALKERS_MAX)
                others = WALKERS_MAX - 1;
            if (boss->phase != others) {
                boss->phase = others;
                boss->formation = 0;
                boss->counter = 0;
            }
            boss->stop_point.x = 0.0f;
            boss->stop_point.y = 0.0f;
            boss->stop_point.z = 4000.0f;
            boss->step = WALKERS_RUN;
            boss->attack_time = 0;
            boss->formation = 0;
            boss->timer = 0;
            sound_play(SE_BOSS_RUSH);
        }
        boss->advance = 0.0f;
        break;
    case WALKERS_RUN:
        if (boss->focus.z < boss->stop_point.z + 1000.0f)
            boss->step = WALKERS_NEAR;
        boss->advance = -speed;
        boss->attack_time = 0;
        boss->formation = 0;
        boss->counter = 0;
        break;
    case WALKERS_NEAR:
        if (boss->focus.z < boss->stop_point.z + 280.0f)
            boss->step = WALKERS_ATTACK;
        boss->advance = -speed * 0.4;
        boss->attack_time = 0;
        boss->formation = 1;
        boss->timer = 0;
        boss->counter++;
        break;
    case WALKERS_ATTACK:
        if (boss->focus.z < boss->stop_point.z) {
            if (boss->timer++ > 150) {
                boss->timer = 0;
                boss->step = WALKERS_LEAVE;
                sound_play(SE_BOSS_RUSH);
            }
            boss->formation = 3;
            boss->advance = 0.0f;
        } else {
            boss->advance = -speed * 0.15;
            boss->formation = 2;
        }
        boss->counter++;
        break;
    case WALKERS_LEAVE:
        boss->stop_point.x = 0.0f;
        boss->stop_point.y = 0.0f;
        boss->stop_point.z = 5500.0f;
        boss->advance = speed;
        if (boss->timer++ > 60) {
            boss->timer = 0;
            boss->step = WALKERS_AWAY;
        }
        boss->formation = 4;
        break;
    default:
        boss->stop_point.x = 0.0f;
        boss->stop_point.y = 0.0f;
        boss->stop_point.z = 5500.0f;
        boss->advance = speed;
        if (boss->position.z > 5500.0f)
            boss->step = WALKERS_WAIT;
        boss->formation = 1;
        break;
    }

    if (boss->phase != 0 && (boss->step == WALKERS_NEAR || boss->step == WALKERS_ATTACK)) {
        Vec look = { 0.0f, 60.0f, 3700.0f };

        look.x = -sin_angle(boss->counter * 160) * 200.0f;
        VEC_SCALE(look, 7.0f);
        VEC_INC(look, boss->position);
        VEC_DIVIDE(look, 8.0f);
        if (boss->step == WALKERS_NEAR)
            ride_move_fast_to(&look);
        else
            ride_move_slow_to(&look);
    } else {
        ride_release();
    }
    boss_walker_attack(boss);
    boss_walker_move(boss);
    boss_walker_motion_update(boss);
}

void boss_walker_follower_update(Boss *boss)
{
    Boss *front;

    boss_walker_life_update(boss);
    front = PARENT(boss);
    if (front == 0) {
        boss->mode = BOSS_MODE_WALKER_LEADER;
        return;
    }
    boss->step = front->step;
    boss->phase = front->phase;
    boss->formation = front->formation;
    boss->counter = front->counter;
    boss->focus = front->focus;
    boss->stop_point = front->stop_point;
    boss->attack_time = front->attack_time;
    boss->advance = front->advance;
    boss_walker_attack(boss);
    boss_walker_move(boss);
    boss_walker_motion_update(boss);
}

void boss_walker_stand_update(Boss *boss)
{
}

void boss_walker_dead_update(Boss *boss)
{
    boss_walker_life_update(boss);
}

void boss_walker_ready_update(Boss *boss)
{
    s32 others;

    boss_walker_life_update(boss);
    boss_walker_gun_aim(boss, 0);
    if (boss->timer > 0) {
        boss->timer--;
        return;
    }
    others = boss_count(ENEMY_COUNT_ALL) - 1;
    if (others < 0)
        others = 0;
    if (others >= WALKERS_MAX)
        others = WALKERS_MAX - 1;
    boss->phase = others;
    boss->formation = 0;
    boss->step = WALKERS_AWAY;
    boss->counter = 0;
    boss->timer = 0;
    boss->stop_point = boss->position;
    boss->focus = boss->stop_point;
    if (boss->parent)
        boss->mode = BOSS_MODE_WALKER_FOLLOWER;
    else
        boss->mode = BOSS_MODE_WALKER_LEADER;
}

void boss_walker_fall_update(Boss *boss)
{
    boss_walker_life_update(boss);
    if (boss->motion != WALKER_LAND) {
        if (boss->position.y > 0.0f) {
            boss->velocity.y -= gravity * 1.2;
            if (boss->motion != WALKER_FALL)
                boss_motion_start(boss, WALKER_FALL);
            if (boss->position.y > 500.0f)
                boss->frame = 0;
        } else {
            boss->position.y = 0.0f;
            boss->velocity.y = 0.0f;
            boss_motion_start(boss, WALKER_LAND);
            landing_dust_create(&boss->position);
            sound_play(SE_BOSS_LAND);
        }
    } else if (MOTION_END(boss)) {
        boss->timer = 30;
        boss->mode = BOSS_MODE_WALKER_READY;
        sound_play(SE_WALKER_READY);
    }
}

void boss_update(Boss *boss)
{
    boss->parts_left = 0;
    switch (boss->mode) {
    case BOSS_MODE_YOSEMITE:
        boss_yosemite_update(boss);
        break;
    case BOSS_MODE_YOSEMITE_RIGHT_ARM:
        boss_yosemite_right_arm_update(boss);
        break;
    case BOSS_MODE_YOSEMITE_LEFT_ARM:
        boss_yosemite_left_arm_update(boss);
        break;
    case BOSS_MODE_YOSEMITE_RIGHT_LAUNCHER:
        boss_yosemite_right_launcher_update(boss);
        break;
    case BOSS_MODE_YOSEMITE_LEFT_LAUNCHER:
        boss_yosemite_left_launcher_update(boss);
        break;
    case BOSS_MODE_AIRCRAFT:
        boss_aircraft_update(boss);
        break;
    case BOSS_MODE_AIRCRAFT_RIGHT_ENGINE:
        boss_aircraft_right_engine_update(boss);
        break;
    case BOSS_MODE_AIRCRAFT_LEFT_ENGINE:
        boss_aircraft_left_engine_update(boss);
        break;
    case BOSS_MODE_DRONE:
        boss_drone_update(boss);
        break;
    case BOSS_MODE_VEHICLE:
        boss_vehicle_update(boss);
        break;
    case BOSS_MODE_WALKER_LEADER:
        boss_walker_leader_update(boss);
        break;
    case BOSS_MODE_WALKER_STAND:
        boss_walker_stand_update(boss);
        break;
    case BOSS_MODE_WALKER_READY:
        boss_walker_ready_update(boss);
        break;
    case BOSS_MODE_WALKER_FOLLOWER:
        boss_walker_follower_update(boss);
        break;
    case BOSS_MODE_WALKER_DEAD:
        boss_walker_dead_update(boss);
        break;
    case BOSS_MODE_WALKER_FALL:
        boss_walker_fall_update(boss);
        break;
    case BOSS_MODE_YOSEMITE_MISSILE:
        boss_yosemite_missile_update(boss);
        break;
    default:
        boss_loop_update(boss);
        break;
    }

    boss->rotation.x += TO_ANGLE(boss->spin.x);
    boss->rotation.y += TO_ANGLE(boss->spin.y);
    boss->rotation.z += TO_ANGLE(boss->spin.z);
    angles_wrap(&boss->rotation);
    VEC_INC(boss->position, boss->velocity);
    boss_motion_step(boss);
    if (boss->draw && boss->visible)
        boss->draw(boss);
    VEC_ADD(boss->eye, player_position, player_velocity);
    boss->old_player_velocity = player_velocity;
}
