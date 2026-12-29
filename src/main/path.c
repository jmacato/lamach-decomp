#include "translate.h"
#include "light.h"
#include "path.h"
#include "game.h"
#include "layer.h"
#include "matrix.h"
#include "vector.h"

/* The tracks of angles are padded to 4 bytes. */
#define READ_ANGLE(out, one) \
    if (flags & (one)) { \
        out = *turns; \
        turns += 2; \
    } else { \
        out = turns[frame]; \
        turns += stride; \
    }

#define READ_VALUE(out, one) \
    if (flags & (one)) { \
        out = *values++; \
    } else { \
        out = values[frame]; \
        values += frames; \
    }

#define PLACE_MODEL() \
    mat_push(); \
    mat_translate(x, y, z); \
    if (angle_z) \
        mat_rotate_z(angle_z); \
    if (angle_y) \
        mat_rotate_y(angle_y); \
    if (angle_x) \
        mat_rotate_x(angle_x);

#define CALL_HOOK() \
    if (hooks) { \
        Hook hook = hooks[i]; \
        if (hook) { \
            Vec position; \
            Angles angles; \
            position.x = x; \
            position.y = y; \
            position.z = z; \
            angles.x = angle_x; \
            angles.y = angle_y; \
            angles.z = angle_z; \
            hook(model, &position, &angles, time); \
        } \
    }

#define READ_SMOOTH_ANGLE(out, one) \
    if (flags & (one)) { \
        out = *turns; \
        turns += 2; \
    } else { \
        f32 turn = (f32)turns[next] - (f32)turns[current]; \
        if (ABS(turn) >= 32768.0f) { \
            if (turn >= 0.0f) \
                turn += -65536.0f; \
            else \
                turn += 65536.0f; \
        } \
        out = (f32)turns[next] + turn * part; \
        turns += stride; \
    }

#define SMOOTH_VALUE() \
    (weight0 * values[before] + weight1 * values[current] + weight2 * values[next] + weight3 * values[after])

#define READ_SMOOTH_VALUE(out, one) \
    if (flags & (one)) { \
        out = *values++; \
    } else { \
        out = SMOOTH_VALUE(); \
        values += frames; \
    }

#define READ_NEXT_VALUE(out) \
    out = SMOOTH_VALUE(); \
    values += frames;

/* The four frames around the time, and the weights of a cubic curve through them. */
#define FIND_FRAMES() \
    before = frame; \
    before--; \
    if (before >= frames) \
        before = 0; \
    current = frame; \
    if (current >= frames) \
        current = frames - 1; \
    next = frame + 1; \
    if (next >= frames) \
        next = frames - 1; \
    after = frame + 2; \
    if (after >= frames) \
        after = frames - 1;

#define FIND_WEIGHTS() \
    weight0 = -part * (part - 1.0f) * (part - 2.0f) / 6.0f; \
    weight1 = (part + 1.0f) * (part - 1.0f) * (part - 2.0f) / 2.0f; \
    weight2 = -(part + 1.0f) * part * (part - 2.0f) / 2.0f; \
    weight3 = (part + 1.0f) * part * (part - 1.0f) / 6.0f;

#define FRACTION(time) ((time) - (f32)(s32)(time))

#define ADVANCE_TIME() \
    time += step; \
    if (time >= frames) \
        time -= frames - loop;

/* The part of a layer that holds the fog. */
extern s32 fog_index;
extern f32 fog_blend;
extern f32 fog_blend_step;

extern void model_draw();

f32 motion_draw_models(const s32 *models, const MotionData *data, f32 time, f32 speed)
{
    u32 count, frames, loop, stride, length, frame, i;
    s32 flags;
    s32 angle_x, angle_y, angle_z;
    const s16 *turns;
    const f32 *values;
    f32 x, y, z;
    f32 step;

    count = *data++;
    length = *data++;
    frames = (u16)length;
    loop = *data++;
    step = *data++;
    step /= 60.0f;
    step *= speed;
    stride = frames + (length & 1);
    frame = time;
    turns = (const s16 *)data;
    if (frame < frames) {
        for (i = 0; i < count; i++) {
            flags = *turns;
            turns += 2;
            READ_ANGLE(angle_x, TRACK_ONE_ANGLE_X)
            READ_ANGLE(angle_y, TRACK_ONE_ANGLE_Y)
            READ_ANGLE(angle_z, TRACK_ONE_ANGLE_Z)
            values = (const f32 *)turns;
            READ_VALUE(x, TRACK_ONE_PLACE_X)
            READ_VALUE(y, TRACK_ONE_PLACE_Y)
            READ_VALUE(z, TRACK_ONE_PLACE_Z)
            if (flags & TRACK_HAS_SCALE) {
                PLACE_MODEL()
                READ_VALUE(x, TRACK_ONE_SCALE_X)
                READ_VALUE(y, TRACK_ONE_SCALE_Y)
                READ_VALUE(z, TRACK_ONE_SCALE_Z)
                if (x != 0.0f || y != 0.0f || z != 0.0f) {
                    mat_scale(x, y, z);
                    model_draw(*models++);
                }
                mat_pop();
            } else {
                PLACE_MODEL()
                model_draw(*models++);
                mat_pop();
            }
            turns = (const s16 *)values;
        }
    }
    ADVANCE_TIME()
    return time;
}

f32 motion_draw_models_hooked(const s32 *models, const MotionData *data, f32 time, f32 speed, Hook *hooks)
{
    u32 count, frames, loop, stride, length, frame, i;
    s32 flags;
    s32 angle_x, angle_y, angle_z;
    const s16 *turns;
    const f32 *values;
    f32 x, y, z;
    s32 model;
    f32 step;

    count = *data++;
    length = *data++;
    frames = (u16)length;
    loop = *data++;
    step = *data++;
    step /= 60.0f;
    step *= speed;
    stride = frames + (length & 1);
    frame = time;
    turns = (const s16 *)data;
    if (frame < frames) {
        for (i = 0; i < count; i++) {
            flags = *turns;
            turns += 2;
            READ_ANGLE(angle_x, TRACK_ONE_ANGLE_X)
            READ_ANGLE(angle_y, TRACK_ONE_ANGLE_Y)
            READ_ANGLE(angle_z, TRACK_ONE_ANGLE_Z)
            values = (const f32 *)turns;
            READ_VALUE(x, TRACK_ONE_PLACE_X)
            READ_VALUE(y, TRACK_ONE_PLACE_Y)
            READ_VALUE(z, TRACK_ONE_PLACE_Z)
            if (flags & TRACK_HAS_SCALE) {
                PLACE_MODEL()
                READ_VALUE(x, TRACK_ONE_SCALE_X)
                READ_VALUE(y, TRACK_ONE_SCALE_Y)
                READ_VALUE(z, TRACK_ONE_SCALE_Z)
                model = *models++;
                if (x != 0.0f || y != 0.0f || z != 0.0f) {
                    mat_scale(x, y, z);
                    model_draw(model);
                }
                CALL_HOOK()
                mat_pop();
            } else {
                PLACE_MODEL()
                model = *models++;
                model_draw(model);
                mat_pop();
                CALL_HOOK()
            }
            turns = (const s16 *)values;
        }
    }
    ADVANCE_TIME()
    return time;
}

f32 motion_read_object(const MotionData *data, f32 time, f32 speed, Vec *position, Angles16 *angles, Vec *scale)
{
    u32 frames, loop, stride, frame;
    f32 step;
    s32 flags;
    const s16 *turns;
    const f32 *values;

    rom_bank_select(BANK_MOTION);
    frames = *++data;
    loop = *++data;
    step = *++data;
    data++;
    step = step / 60.0f * speed;
    stride = frames + (frames & 1);
    frame = time;
    turns = (const s16 *)data;
    if (frame < frames) {
        flags = *turns;
        turns += 2;
        READ_ANGLE(angles->x, TRACK_ONE_ANGLE_X)
        READ_ANGLE(angles->y, TRACK_ONE_ANGLE_Y)
        READ_ANGLE(angles->z, TRACK_ONE_ANGLE_Z)
        values = (const f32 *)turns;
        READ_VALUE(position->x, TRACK_ONE_PLACE_X)
        READ_VALUE(position->y, TRACK_ONE_PLACE_Y)
        READ_VALUE(position->z, TRACK_ONE_PLACE_Z)
        if (flags & TRACK_HAS_SCALE) {
            READ_VALUE(scale->x, TRACK_ONE_SCALE_X)
            READ_VALUE(scale->y, TRACK_ONE_SCALE_Y)
            READ_VALUE(scale->z, TRACK_ONE_SCALE_Z)
        } else {
            scale->x = scale->y = scale->z = 1.0f;
        }
    }
    ADVANCE_TIME()
    return time;
}

f32 motion_read_object_smooth(const MotionData *data, f32 time, f32 speed, Vec *position, Angles16 *angles, Vec *scale)
{
    u32 frames, loop;
    f32 step;
    u32 stride, frame;
    f32 part;
    u32 before, current, next, after;
    f32 weight0, weight1, weight2, weight3;
    const s16 *turns;
    const f32 *values;
    s32 flags;
    s32 whole;

    rom_bank_select(BANK_MOTION);
    frames = *++data;
    loop = *++data;
    step = *++data;
    data++;
    step = step / 60.0f * speed;
    stride = frames + (frames & 1);
    frame = time;
    part = FRACTION(time);
    FIND_FRAMES()
    whole = time;
    FIND_WEIGHTS()
    turns = (const s16 *)data;
    if (frame < frames) {
        flags = *turns;
        turns += 2;
        READ_SMOOTH_ANGLE(angles->x, TRACK_ONE_ANGLE_X)
        READ_SMOOTH_ANGLE(angles->y, TRACK_ONE_ANGLE_Y)
        READ_SMOOTH_ANGLE(angles->z, TRACK_ONE_ANGLE_Z)
        values = (const f32 *)turns;
        READ_SMOOTH_VALUE(position->x, TRACK_ONE_PLACE_X)
        READ_SMOOTH_VALUE(position->y, TRACK_ONE_PLACE_Y)
        READ_SMOOTH_VALUE(position->z, TRACK_ONE_PLACE_Z)
        if (flags & TRACK_HAS_SCALE) {
            READ_SMOOTH_VALUE(scale->x, TRACK_ONE_SCALE_X)
            READ_SMOOTH_VALUE(scale->y, TRACK_ONE_SCALE_Y)
            READ_SMOOTH_VALUE(scale->z, TRACK_ONE_SCALE_Z)
        } else {
            scale->x = scale->y = scale->z = 1.0f;
        }
    }
    ADVANCE_TIME()
    return time;
}

f32 path_read_view(const CameraPath *data, f32 time, f32 speed, Vec *eye, Vec *target, f32 *roll, f32 *zoom)
{
    s32 flags;

    rom_bank_select(BANK_CULLING);
    flags = *data++;
    if ((flags & ~15) == PATH_MAGIC) {
        u32 frames, loop;
        f32 step;
        u32 frame;
        f32 part;
        u32 before, current, next, after;
        f32 weight0, weight1, weight2, weight3;
        const f32 *values;
        f32 eye_x, eye_y, eye_z;
        f32 target_x, target_y, target_z;
        f32 new_roll, new_zoom;

        frames = *data++;
        loop = *data++;
        step = *data++;
        step = step / 60.0f * speed;
        if (time < 0.0f)
            time = 0.0f;
        else if (time >= frames)
            time = frames;
        frame = time;
        values = (const f32 *)data;
        FIND_FRAMES()
        part = FRACTION(time);
        FIND_WEIGHTS()
        READ_NEXT_VALUE(eye_x)
        READ_NEXT_VALUE(eye_y)
        READ_NEXT_VALUE(eye_z)
        READ_NEXT_VALUE(target_x)
        READ_NEXT_VALUE(target_y)
        READ_NEXT_VALUE(target_z)
        if (flags & PATH_HAS_ROLL) {
            READ_NEXT_VALUE(new_roll)
        } else {
            new_roll = 0.0f;
        }
        if (flags & PATH_HAS_ZOOM) {
            READ_NEXT_VALUE(new_zoom)
        } else {
            new_zoom = *values;
        }
        eye->x = eye_x;
        eye->y = eye_y;
        eye->z = eye_z;
        target->x = target_x;
        target->y = target_y;
        target->z = target_z;
        *roll = new_roll;
        *zoom = new_zoom;
        ADVANCE_TIME()
    }
    return time;
}

void fog_set(f32 distance, f32 ambient, f32 attenuation, f32 start, f32 scroll_fog, f32 scroll_attenuation,
             u8 red, u8 green, u8 blue)
{
    Layer *view = layer_get();

    view->fog_red = red;
    view->fog_green = green;
    view->fog_blue = blue;
    view->fog_density = 1.0f / distance;
    view->fog_start = (s32)(start * 16384.0);
    view->fog_attenuation = (s32)(attenuation * 255.0);
    view->fog_ambient = (u8)(s32)(ambient * 255.0);
    view->scroll_fog = (s32)(scroll_fog * 255.0);
    view->scroll_attenuation = (s32)(scroll_attenuation * 255.0);
}

void fog_reset(void)
{
    fog_index = 0;
    fog_blend = fog_blend_step = 0.0f;
}

s32 fog_get_index(void)
{
    return fog_index;
}

#define FOG_COUNT 32

#define MIX(field) ((to->field - from->field) * fog_blend + from->field)
#define MIX_COLOR(field) ((s32)(MIX(field) * 255.0f + 0.5f))

void fog_run(const Fog *fogs, const Vec *eye, const Vec *direction)
{
    const Fog *from, *to;
    Vec offset;
    s32 next;

    if (fog_blend < 1.0f) {
        fog_blend += fog_blend_step;
        if (fog_blend > 1.0f) {
            fog_index++;
            if (fog_index > FOG_COUNT - 1)
                fog_index = 0;
            fog_blend = fog_blend_step = 0.0f;
        }
    }
    from = &fogs[fog_index];
    next = fog_index + 1;
    if (next >= FOG_COUNT)
        next = 0;
    to = &fogs[next];
    offset.x = eye->x - to->position.x;
    offset.y = eye->y - to->position.y;
    offset.z = eye->z - to->position.z;
    if (VEC_DOT(offset, offset) < to->radius * to->radius) {
        fog_blend = 0.0f;
        fog_blend_step = FRAME_SECONDS / to->seconds;
    }
    fog_set(MIX(distance), MIX(ambient), MIX(attenuation), MIX(start), MIX(scroll_fog), MIX(scroll_attenuation),
            MIX_COLOR(red), MIX_COLOR(green), MIX_COLOR(blue));
}

void fog_blend_start(f32 seconds)
{
    fog_blend = 0.0f;
    fog_blend_step = FRAME_SECONDS / seconds;
}
