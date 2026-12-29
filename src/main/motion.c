#include "translate.h"
#include "ai.h"
#include "fast_sqrt.h"
#include "player.h"
#include "game.h"
#include "vector.h"

extern u16 motion_lengths[];

#define STEP_FRAMES_MAX 8

#define HALF_TURN 3.14159
#define FULL_TURN 6.28318
#define DEGREES_TO_RADIANS(x) ((f32)((x) * PI / 180.0))

#define FRAME(p) (motion_table[(p)->motion].frames[(p)->frame])

#define CLAMP(value, low, high) \
    if ((value) < (low)) { \
        (value) = (low); \
    } \
    if ((value) > (high)) { \
        (value) = (high); \
    }

/* Each of these sets the step of one part to its next angle in the frame. */
#define TURN(part) \
    (part).twist.x = (angle->x - (part).angle.x) * scale; \
    (part).twist.y = (angle->y - (part).angle.y) * scale; \
    (part).twist.z = (angle->z - (part).angle.z) * scale; \
    angle++

#define TURN_WRAPPED(part) \
    VEC_SUB((part).twist, *angle, (part).angle); \
    angle++; \
    if ((part).twist.x < -HALF_TURN) { \
        (part).twist.x += FULL_TURN; \
    } \
    if ((part).twist.x > HALF_TURN) { \
        (part).twist.x -= FULL_TURN; \
    } \
    (part).twist.x = scale * (part).twist.x; \
    (part).twist.y = scale * (part).twist.y; \
    (part).twist.z = scale * (part).twist.z

#define TURN_SMOOTH(part) \
    (part).twist.x += (angle->x - (part).angle.x) * scale; \
    (part).twist.y += (angle->y - (part).angle.y) * scale; \
    (part).twist.z += (angle->z - (part).angle.z) * scale; \
    VEC_DIVIDE((part).twist, 2.0f); \
    angle++

#define TURN_SPIN(part) \
    (part).twist.x += (angle->x - (part).angle.x + (part).spin.x) * scale; \
    (part).twist.y += (angle->y - (part).angle.y + (part).spin.y) * scale; \
    (part).twist.z += (angle->z - (part).angle.z + (part).spin.z) * scale; \
    VEC_DIVIDE((part).twist, 2.0f); \
    angle++

#define REST(part) (part).force = (part).torque = vec_zero

#define STEP(part) VEC_INC((part).angle, (part).twist)

void motion_blend(Enemy *p)
{
    const Vec *angle;
    f32 scale;

    rom_bank_select(BANK_MOTION);
    angle = FRAME(p).angles;
    if ((MOTION_FLAGS(p) & MF_NO_BLEND) && p->frame > 0) {
        scale = 1.0f;
        p->parts[PART_WAIST].twist.x = 0.0f;
        p->parts[PART_WAIST].twist.y = 0.0f;
        p->parts[PART_WAIST].twist.z = 0.0f;
        p->parts[PART_WAIST].angle.x = angle->x;
        p->parts[PART_WAIST].angle.y = angle->y;
        p->parts[PART_WAIST].angle.z = angle->z;
        angle++;
    } else {
        scale = 1.0f;
        if (p->frame_time > scale) {
            scale /= p->frame_time;
        }
        TURN(p->parts[PART_WAIST]);
    }
    TURN_SPIN(p->parts[PART_CHEST]);
    TURN_SMOOTH(p->parts[PART_NECK]);
    TURN_SPIN(p->parts[PART_HEAD]);
    TURN_WRAPPED(p->parts[PART_RIGHT_ARM]);
    TURN_SMOOTH(p->parts[PART_RIGHT_FOREARM]);
    TURN(p->parts[PART_RIGHT_HAND]);
    TURN_WRAPPED(p->parts[PART_LEFT_ARM]);
    TURN_SMOOTH(p->parts[PART_LEFT_FOREARM]);
    TURN(p->parts[PART_LEFT_HAND]);
    TURN_SMOOTH(p->parts[PART_RIGHT_THIGH]);
    TURN_SMOOTH(p->parts[PART_RIGHT_SHIN]);
    TURN(p->parts[PART_RIGHT_FOOT]);
    TURN_SMOOTH(p->parts[PART_LEFT_THIGH]);
    TURN_SMOOTH(p->parts[PART_LEFT_SHIN]);
    TURN(p->parts[PART_LEFT_FOOT]);

    p->body_offset_step.x = (FRAME(p).position.x * enemy_kinds[p->type].height - p->body_offset.x) * scale;
    p->body_offset_step.y = (FRAME(p).position.y * enemy_kinds[p->type].height - p->body_offset.y) * scale;
    p->body_offset_step.z = (FRAME(p).position.z * enemy_kinds[p->type].height - p->body_offset.z) * scale;

    REST(p->parts[PART_WAIST]);
    REST(p->parts[PART_CHEST]);
    REST(p->parts[PART_NECK]);
    REST(p->parts[PART_HEAD]);
    REST(p->parts[PART_RIGHT_ARM]);
    REST(p->parts[PART_RIGHT_FOREARM]);
    REST(p->parts[PART_RIGHT_HAND]);
    REST(p->parts[PART_LEFT_ARM]);
    REST(p->parts[PART_LEFT_FOREARM]);
    REST(p->parts[PART_LEFT_HAND]);
    REST(p->parts[PART_RIGHT_THIGH]);
    REST(p->parts[PART_RIGHT_SHIN]);
    REST(p->parts[PART_RIGHT_FOOT]);
    REST(p->parts[PART_LEFT_THIGH]);
    REST(p->parts[PART_LEFT_SHIN]);
    REST(p->parts[PART_LEFT_FOOT]);
}

f32 motion_frame_start(Enemy *p, f32 scale)
{
    f32 rate;
    u32 time;
    const Vec *angle;

    rom_bank_select(BANK_MOTION);
    time = FRAME(p).time;
    if (time & FRAME_LAST) {
        time &= ~FRAME_LAST;
        p->end_pose = 1;
    } else {
        p->end_pose = 2;
    }
    rate = 1.0f;
    if (time == 0) {
        time = motion_table[p->motion].time * 1.5;
        rate = 0.667f;
    }

    if ((MOTION_FLAGS(p) & MF_NO_BLEND) && p->frame > 0) {
        p->frame_time = time;
    } else {
        if (MOTION_FLAGS(p) & (MF_AIM | MF_RECOIL)) {
            if ((players[0].flags | players[1].flags) & PLAYER_HURT) {
                rate *= 2.0f;
            }
            rate += aiming_count / 2.0;
            rate *= enemy_motion_rate_time * enemy_motion_rate * enemy_kinds[p->type].aim_stretch
                * p->motion_stretch
                  * (motion_table[p->motion].stretch + p->extra_stretch);
        } else if (MOTION_FLAGS(p) & MF_HIT) {
            rate = motion_table[p->motion].stretch;
        } else {
            rate = motion_table[p->motion].stretch * p->motion_stretch;
        }
        rate *= scale;
        if (rate < 0.2) {
            rate = 0.2f;
        }
        if (rate < 1.0f && !(MOTION_FLAGS(p) & (MF_CYCLE | MF_NO_BLEND))) {
            f32 slow = rate;

            if (slow < 0.7) {
                slow = 0.7f;
            }
            slow = 1.0f - (1.0f - slow) * (p->length - p->time) / p->length;
            slow *= 1.0 - (1.0f - rate) * 0.6;
            p->frame_time += time * slow;
        } else {
            p->frame_time += time * rate;
        }
        if (p->frame_time == 0.0f) {
            p->frame_time = 1.0f;
        }
    }

    angle = FRAME(p).angles;
    if (p->parts[PART_WAIST].angle.x - angle->x < -HALF_TURN) {
        p->parts[PART_WAIST].angle.x += FULL_TURN;
    }
    if (p->parts[PART_WAIST].angle.x - angle->x > HALF_TURN) {
        p->parts[PART_WAIST].angle.x -= FULL_TURN;
    }
    if (p->parts[PART_WAIST].angle.z - angle->z < -HALF_TURN) {
        p->parts[PART_WAIST].angle.z += FULL_TURN;
    }
    if (p->parts[PART_WAIST].angle.z - angle->z > HALF_TURN) {
        p->parts[PART_WAIST].angle.z -= FULL_TURN;
    }
    return rate;
}

void motion_start(Enemy *p, s32 motion)
{
    s32 i;
    f32 scale;

    rom_bank_select(BANK_MOTION);
    if (p->motion) {
        if ((MOTION_FLAGS(p) & MF_CYCLE) && (motion_table[motion].flags & MF_CYCLE)) {
            for (i = 0; i < STEP_FRAMES_MAX; i++) {
                if (motion_table[motion].frames[i].time & FRAME_LAST) {
                    break;
                }
            }
            i--;
            if (i >= 0) {
                p->length = motion_lengths[motion] - motion_table[motion].frames[i].time;
                if (p->frame_time < 0.0f) {
                    p->frame_time = 0.0f;
                }
                p->frame_time += i;
                p->frame = i;
            } else {
                if (p->frame_time < 0.0f) {
                    p->frame_time = 0.0f;
                } else if (p->frame_time > 1.0f) {
                    p->frame_time = 1.0f;
                }
                p->frame = 0;
            }
        } else {
            p->frame = 0;
            p->length = motion_lengths[motion];
            p->frame_time = 0.0f;
        }

        if ((MOTION_FLAGS(p) & MF_HIT) && (motion_table[motion].flags & MF_HIT)) {
            scale = 1.6f;
        } else {
            scale = 1.0f;
        }
        p->motion = motion;
        p->time = 0;
        p->length *= motion_frame_start(p, scale) * 1.5;
        if (!(MOTION_FLAGS(p) & MF_HIT)) {
            p->hit_count = 0;
        }
    }
}

void motion_flinch(Enemy *p, s32 motion)
{
    s32 old_motion;
    s32 old_frame;
    u32 time;

    rom_bank_select(BANK_MOTION);
    if (p->motion) {
        old_motion = p->motion;
        old_frame = p->frame;
        time = p->frame_time;
        p->motion = motion;
        p->frame = 0;
        p->frame_time = 1.0f;
        motion_blend(p);
        p->motion = old_motion;
        p->frame = old_frame;
        p->frame_time = time + enemy_kinds[p->type].flinch_time;
    }
}

void motion_stop(Enemy *p)
{
    p->frame_time = 0.0f;
    p->end_pose = 0;
}

f32 enemy_angle_from_behind(Enemy *p, const Vec *target)
{
    Vec way;

    mat_push_unit();
    mat_rotate_yxz_back(&p->rotation);
    translate_back(&p->center);
    mat_apply(*target, &way);
    mat_pop();
    return -atan2_radians(-way.x, -way.z);
}

f32 enemy_angle_to(Enemy *p, const Vec *target)
{
    Vec way;

    mat_push_unit();
    mat_rotate_yxz_back(&p->rotation);
    translate_back(&p->center);
    mat_apply(*target, &way);
    mat_pop();
    return -atan2_radians(way.x, way.z);
}

void enemy_look_angles(Enemy *p, const Vec *target, Vec *angle)
{
    Vec way;

    mat_push_unit();
    mat_rotate_yxz_back(&p->rotation);
    translate_back(&p->center);
    mat_translate(0.0f, -6.0f, 0.0f);
    mat_apply(*target, &way);
    mat_pop();
    angle->y = -atan2_radians(way.x, way.z);
    angle->x = atan2_radians(way.y, FAST_SQRT(way.x * way.x + way.z * way.z));
    angle->z = 0.0f;
}

void motion_run(Enemy *p)
{
    f32 strength;
    s32 turn;
    Vec unused;
    Vec change;
    Vec angle;
    Vec look;
    Vec offset;

    if (p->state & FIGHTER_FROZEN) {
        return;
    }
    rom_bank_select(BANK_MOTION);
    p->extra_stretch *= 0.96f;
    if (p->motion == MOTION_NONE) {
        if (p->frame_time > 0.0f) {
            p->frame_time -= 1.0f;
            if (p->frame_time <= 0.0f) {
                p->end_pose = 0;
            }
        }
        body_physics_run(p);
        return;
    }

    if (!(MOTION_FLAGS(p) & MF_HIT) && p->hit_time <= 0) {
        p->extra_damage = 0;
    }
    if (p->hit_time > 0) {
        p->hit_time--;
    }
    p->stiff_time = ENEMY_STIFF;

    motion_blend(p);
    p->time++;
    if (p->frame_time > 0.0f) {
        p->frame_time -= 1.0f;
    }
    while (p->frame_time < 1.0f) {
        if (p->end_pose <= 0 || --p->end_pose <= 0) {
            p->frame_time = 0.0f;
            break;
        }
        p->frame++;
        motion_frame_start(p, 1.0f);
    }

    STEP(p->parts[PART_WAIST]);
    STEP(p->parts[PART_CHEST]);
    STEP(p->parts[PART_NECK]);
    STEP(p->parts[PART_HEAD]);
    STEP(p->parts[PART_RIGHT_ARM]);
    STEP(p->parts[PART_RIGHT_FOREARM]);
    STEP(p->parts[PART_RIGHT_HAND]);
    STEP(p->parts[PART_LEFT_ARM]);
    STEP(p->parts[PART_LEFT_FOREARM]);
    STEP(p->parts[PART_LEFT_HAND]);
    STEP(p->parts[PART_RIGHT_THIGH]);
    STEP(p->parts[PART_RIGHT_SHIN]);
    STEP(p->parts[PART_RIGHT_FOOT]);
    STEP(p->parts[PART_LEFT_THIGH]);
    STEP(p->parts[PART_LEFT_SHIN]);
    STEP(p->parts[PART_LEFT_FOOT]);

    VEC_INC(p->body_offset, p->body_offset_step);
    mat_push_unit();
    mat_rotate_yxz(&p->rotation);
    mat_apply(p->body_offset, &offset);
    VEC_ADD(p->center, p->position, offset);
    mat_pop();

    if (MOTION_FLAGS(p) & (MF_LOOK_HEAD | MF_LOOK_CHEST | MF_TURN_AIM | MF_PITCH_AIM | MF_TURN_FAST)) {
        enemy_look_angles(p, &p->aim, &look);
    }
    if (MOTION_FLAGS(p) & MF_PITCH_AIM) {
        p->spin.z = p->spin.x = 0.0f;
        p->rotation.x += TO_ANGLE(look.x / 2.0f);
        p->spin.y = look.y * 0.7;
    } else if (MOTION_FLAGS(p) & (MF_TURN_AIM | MF_TURN_FAST)) {
        if (MOTION_FLAGS(p) & MF_TURN_SLOW) {
            strength = 0.015f;
        } else if (MOTION_FLAGS(p) & (MF_AIM | MF_RECOIL)) {
            strength = 0.03f / (enemy_motion_rate * enemy_motion_rate_time * p->motion_stretch);
        } else {
            strength = 0.02f;
        }
        if (MOTION_FLAGS(p) & MF_TURN_FAST) {
            strength *= 4.0f;
        }
        p->spin.y += strength * look.y;
        p->spin.y /= 2.0f;
    } else if (MOTION_FLAGS(p) & (MF_TURN_MOVE | MF_TURN_QUICK)) {
        if (p->velocity.x * p->velocity.x + p->velocity.z * p->velocity.z > 0.01f) {
            turn = -atan2_angle(p->velocity.x, p->velocity.z) - p->rotation.y;
            turn = (s16)turn;
            if (MOTION_FLAGS(p) & MF_TURN_QUICK) {
                p->spin.y += TO_RADIANS(turn) / 8.0f;
            } else {
                p->spin.y += TO_RADIANS(turn) / 16.0f;
            }
        }
        p->spin.y /= 2.0f;
    } else if (MOTION_FLAGS(p) & MF_TURN_AWAY) {
        p->spin.y = enemy_angle_from_behind(p, &player_position) * 0.02f;
    }

    p->rotation.x += TO_ANGLE(p->spin.x);
    p->rotation.y += TO_ANGLE(p->spin.y);
    p->rotation.z += TO_ANGLE(p->spin.z);
    if (MOTION_FLAGS(p) & (MF_RECOIL | MF_HIT | MF_TURN_AIM | MF_STEADY | MF_LOW)) {
        VEC_SCALE(p->spin, 0.5f);
    } else {
        VEC_SCALE(p->spin, 0.8f);
    }
    if (MOTION_FLAGS(p) & MF_FLY) {
        p->rotation.x = p->rotation.x * 0.92;
        p->rotation.z = p->rotation.z * 0.92;
    } else {
        p->rotation.x = p->rotation.z = 0;
    }

    if (MOTION_FLAGS(p) & MF_LOOK_CHEST) {
        if (MOTION_FLAGS(p) & (MF_AIM | MF_RECOIL)) {
            strength = 0.035f / (enemy_motion_rate * enemy_motion_rate_time * p->motion_stretch);
        } else {
            strength = 0.035f;
        }
        VEC_SUB(change, look, p->parts[PART_CHEST].spin);
        angle = p->parts[PART_CHEST].angle;
        VEC_INC_BY(angle, change, strength);
        CLAMP(angle.x, -DEGREES_TO_RADIANS(70), DEGREES_TO_RADIANS(70))
        CLAMP(angle.y, -DEGREES_TO_RADIANS(90), DEGREES_TO_RADIANS(90))
        CLAMP(angle.z, -DEGREES_TO_RADIANS(50), DEGREES_TO_RADIANS(50))
        VEC_SUB(change, angle, p->parts[PART_CHEST].angle);
        VEC_INC(p->parts[PART_CHEST].spin, change);
        p->parts[PART_CHEST].angle = angle;
        VEC_SCALE(look, 0.9f);
    }
    VEC_INC_BY(p->parts[PART_CHEST].angle, p->parts[PART_CHEST].spin, -0.01f);
    VEC_SCALE(p->parts[PART_CHEST].spin, 0.99f);

    if (MOTION_FLAGS(p) & MF_LOOK_HEAD) {
        VEC_SUB(change, look, p->parts[PART_HEAD].spin);
        VEC_SUB(change, change, p->parts[PART_CHEST].spin);
        angle = p->parts[PART_HEAD].angle;
        angle.x += change.x / 24.0f;
        angle.y += change.y / 24.0f;
        angle.z += change.z / 24.0f;
        CLAMP(angle.x, -DEGREES_TO_RADIANS(60), DEGREES_TO_RADIANS(60))
        CLAMP(angle.y, -DEGREES_TO_RADIANS(100), DEGREES_TO_RADIANS(100))
        CLAMP(angle.z, -DEGREES_TO_RADIANS(60), DEGREES_TO_RADIANS(60))
        VEC_SUB(change, angle, p->parts[PART_HEAD].angle);
        VEC_INC(p->parts[PART_HEAD].spin, change);
        p->parts[PART_HEAD].angle = angle;
    }
    VEC_INC_BY(p->parts[PART_HEAD].angle, p->parts[PART_HEAD].spin, -0.01f);
    VEC_SCALE(p->parts[PART_HEAD].spin, 0.99f);
}

void motion_set(Enemy *p, s32 motion)
{
    const Vec *angle;
    Vec offset;

    rom_bank_select(BANK_MOTION);
    p->frame = 0;
    p->motion = motion;

    angle = FRAME(p).angles;
    p->parts[PART_WAIST].angle = *angle++;
    p->parts[PART_CHEST].angle = *angle++;
    p->parts[PART_NECK].angle = *angle++;
    p->parts[PART_HEAD].angle = *angle++;
    p->parts[PART_RIGHT_ARM].angle = *angle++;
    p->parts[PART_RIGHT_FOREARM].angle = *angle++;
    p->parts[PART_RIGHT_HAND].angle = *angle++;
    p->parts[PART_LEFT_ARM].angle = *angle++;
    p->parts[PART_LEFT_FOREARM].angle = *angle++;
    p->parts[PART_LEFT_HAND].angle = *angle++;
    p->parts[PART_RIGHT_THIGH].angle = *angle++;
    p->parts[PART_RIGHT_SHIN].angle = *angle++;
    p->parts[PART_RIGHT_FOOT].angle = *angle++;
    p->parts[PART_LEFT_THIGH].angle = *angle++;
    p->parts[PART_LEFT_SHIN].angle = *angle++;
    p->parts[PART_LEFT_FOOT].angle = *angle++;

    p->parts[PART_WAIST].twist = vec_zero;
    p->parts[PART_CHEST].twist = vec_zero;
    p->parts[PART_NECK].twist = vec_zero;
    p->parts[PART_HEAD].twist = vec_zero;
    p->parts[PART_RIGHT_ARM].twist = vec_zero;
    p->parts[PART_RIGHT_FOREARM].twist = vec_zero;
    p->parts[PART_RIGHT_HAND].twist = vec_zero;
    p->parts[PART_LEFT_ARM].twist = vec_zero;
    p->parts[PART_LEFT_FOREARM].twist = vec_zero;
    p->parts[PART_LEFT_HAND].twist = vec_zero;
    p->parts[PART_RIGHT_THIGH].twist = vec_zero;
    p->parts[PART_RIGHT_SHIN].twist = vec_zero;
    p->parts[PART_RIGHT_FOOT].twist = vec_zero;
    p->parts[PART_LEFT_THIGH].twist = vec_zero;
    p->parts[PART_LEFT_SHIN].twist = vec_zero;
    p->parts[PART_LEFT_FOOT].twist = vec_zero;

    p->body_offset_step = vec_zero;
    p->body_offset.x = FRAME(p).position.x * enemy_kinds[p->type].height;
    p->body_offset.y = FRAME(p).position.y * enemy_kinds[p->type].height;
    p->body_offset.z = FRAME(p).position.z * enemy_kinds[p->type].height;
    mat_push_unit();
    mat_rotate_yxz(&p->rotation);
    mat_apply(p->body_offset, &offset);
    VEC_ADD(p->center, p->position, offset);
    mat_pop();

    p->frame_time = 0.0f;
    p->length = motion_lengths[motion];
    p->length *= motion_frame_start(p, 1.0f);
    p->time = 0;
}

s32 motion_time(const Frame *frame)
{
    s32 total;
    u32 time;

    if (frame == 0) {
        return 0;
    }
    total = 0;
    do {
        time = frame->time;
        total += time & FRAME_TIME;
        frame++;
    } while (!(time & FRAME_LAST));
    return total;
}

void motion_lengths_init(void)
{
    s32 i;

    rom_bank_select(BANK_MOTION);
    for (i = 0; i < motion_count; i++) {
        motion_lengths[i] = motion_table[i].time + motion_time(motion_table[i].frames);
    }
}
