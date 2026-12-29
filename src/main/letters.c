#include "translate.h"
#include "enemy.h"
#include "camera.h"
#include "layer.h"
#include "screen.h"

#define FONT_COUNT 5
#define LETTER_WIDTH 20.0f

/* Radius of the sphere for letters_draw_on_sphere() and the angle of one unit on it */
#define SPHERE_RADIUS 30.0f
#define SPHERE_ANGLE 512.0f

#define DRAW_LETTER(letter) \
    if ((letter) > ' ') { \
        if (sight_room-- > 0) \
            letters_draw_one(letter); \
        sight_count++; \
    }

/* A letter that shows its back is turned to the front. */
#define TURN_TO_FRONT(angle) \
    if (angle > 0x4000 && angle < 0xC000) \
        angle += 0x8000

extern s32 letters_font;
extern f32 letters_size;
extern Angles letters_view;
extern Angles letters_turn;

extern void model_draw();

/* One model number for each character code */
s32 *letters_fonts[] = {
    letter_models_1, letter_models_2, letter_models_3, letter_models_4, letter_models_5,
};

static __inline__ void rotate(s32 pitch, s32 yaw, s32 roll)
{
    if (yaw)
        mat_rotate_y(yaw);
    if (pitch)
        mat_rotate_x(pitch);
    if (roll)
        mat_rotate_z(roll);
}

void letters_init(void)
{
    letters_font = 0;
    letters_size = 0.1f;
    letters_view.x = letters_view.y = letters_view.z = 0;
    letters_turn.x = letters_turn.y = letters_turn.z = 0;
}

void letters_set_font(u32 font)
{
    if (font < FONT_COUNT)
        letters_font = font;
}

void letters_set_size(f32 size)
{
    letters_size = size;
}

void letters_draw_one(s32 letter)
{
    model_draw(letters_fonts[letters_font][letter & 127]);
}

void letters_draw_to_camera(const u8 *text)
{
    mat_push();
    mat_multiply(&camera.heading);
    mat_scale(letters_size, letters_size, letters_size);
    while (*text) {
        letters_draw_one(*text);
        mat_translate(LETTER_WIDTH, 0.0f, 0.0f);
        text++;
    }
    mat_pop();
}

void letters_draw(const u8 *text, f32 x, f32 y, f32 z, s32 pitch, s32 yaw, s32 roll)
{
    SELECT_LAYER(overlay_layer);
    mat_push();
    mat_translate(x, y, z);
    rotate(pitch, yaw, roll);
    mat_scale(letters_size, letters_size, letters_size);
    while (*text) {
        DRAW_LETTER(*text);
        mat_translate(LETTER_WIDTH, 0.0f, 0.0f);
        text++;
    }
    mat_pop();
    SELECT_LAYER(world_layer);
}

void letters_draw_centered(const u8 *text, f32 x, f32 y, f32 z, s32 pitch, s32 yaw, s32 roll)
{
    s32 length = string_length(text);

    SELECT_LAYER(overlay_layer);
    mat_push();
    mat_translate(x, y, z);
    rotate(pitch, yaw, roll);
    mat_scale(letters_size, letters_size, letters_size);
    mat_translate(-10 - length * 10, 0.0f, 0.0f);
    while (*text) {
        DRAW_LETTER(*text);
        mat_translate(LETTER_WIDTH, 0.0f, 0.0f);
        text++;
    }
    mat_pop();
    SELECT_LAYER(world_layer);
}

void letters_set_view(s32 pitch, s32 yaw)
{
    letters_view.x = pitch;
    letters_view.y = yaw;
}

void letters_set_turn(s32 pitch, s32 yaw, s32 roll)
{
    letters_turn.x = pitch;
    letters_turn.y = yaw;
    letters_turn.z = roll;
}

void letters_draw_on_sphere(const u8 *text, f32 x, f32 y)
{
    s32 pitch;
    s32 yaw;
    s32 angle;

    mat_push();
    mat_translate(0.0f, 0.0f, SPHERE_RADIUS);
    if (letters_view.y)
        mat_rotate_y(letters_view.y);
    if (letters_view.x)
        mat_rotate_x(letters_view.x);
    SELECT_LAYER(overlay_layer);
    pitch = y * SPHERE_ANGLE;
    while (*text) {
        mat_push();
        yaw = x * -SPHERE_ANGLE;
        mat_translate(x, y, cos_angle(pitch) * cos_angle(yaw) * SPHERE_RADIUS - SPHERE_RADIUS);
        mat_scale(letters_size, letters_size, letters_size);
        angle = (yaw + letters_turn.y) & 0xFFFF;
        TURN_TO_FRONT(angle);
        if (angle)
            mat_rotate_y(angle);
        angle = (pitch + letters_turn.x) & 0xFFFF;
        TURN_TO_FRONT(angle);
        if (angle)
            mat_rotate_x(angle);
        if (letters_turn.z) {
            angle = letters_turn.z & 0xFFFF;
            TURN_TO_FRONT(angle);
            mat_rotate_z(angle);
        }
        DRAW_LETTER(*text);
        mat_pop();
        x += letters_size * LETTER_WIDTH;
        text++;
    }
    SELECT_LAYER(world_layer);
    mat_pop();
}
