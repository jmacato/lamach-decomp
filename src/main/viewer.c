#include "translate.h"
#include "camera.h"
#include "pad.h"
#include "boss.h"
#include "light.h"
#include "message.h"
#include "ai.h"
#include "render.h"
#include "sound.h"
#include "stage.h"
#include "text.h"
#include "viewer.h"
#include "vector.h"
#include "matrix.h"

#define SOUND_STOP_ALL 0xA00001
#define SOUND_PLAY 0xA01000
#define NO_MODEL -1

extern f32 float_pi;
extern s32 viewer_animation;
extern s32 viewer_boss;
extern s32 viewer_model;
extern s32 viewer_shape;
extern s32 viewer_pitch;
extern s32 viewer_yaw;
extern s32 viewer_roll;
extern s32 viewer_pattern;
extern s32 viewer_texture_bank;
extern s32 viewer_boss_angle;
extern s32 viewer_sound;
extern s32 viewer_sound_bank;

extern void model_draw();

#define TURN(held) \
    if (held & PAD_RIGHT) \
        viewer_yaw += 256; \
    if (held & PAD_LEFT) \
        viewer_yaw -= 256; \
    if (held & PAD_UP) \
        viewer_pitch -= 256; \
    if (held & PAD_DOWN) \
        viewer_pitch += 256

void viewer_init(void)
{
    viewer_pitch = viewer_yaw = viewer_roll = 0;
    viewer_model = viewer_boss = viewer_shape = viewer_animation = 0;
    viewer_pattern = 0;
    viewer_texture_bank = 0;
    viewer_sound = 0;
    viewer_sound_bank = 0;
}

void viewer_move_camera(void)
{
    f32 distance;

    camera.rotation.y = -axes[0].middle / 128.0 * float_pi * 32768.0 / PI;
    camera.rotation.x = (axes[2].middle + 128) / 128.0 * float_pi * 32768.0 / PI;
    distance = (u32)axes[4].middle;
    camera.position.x = sin_angle(camera.rotation.y) * cos_angle(camera.rotation.x) * distance;
    camera.position.z = cos_angle(camera.rotation.y) * cos_angle(camera.rotation.x) * -distance;
    camera.position.y = -sin_angle(camera.rotation.x) * distance + (axes[6].middle - 128) / 4;
}

void viewer_show_models(void)
{
    s32 held = pads[0].held;
    s32 bank_held = pads[1].held;
    s32 pressed = pads[0].pressed;
    s32 bank_pressed = pads[1].pressed;
    s32 step;

    mat_push_unit();
    mat_rotate_x(viewer_pitch);
    mat_rotate_y(viewer_yaw);
    if (polygon_viewer_models[viewer_model] != NO_MODEL)
        model_draw(polygon_viewer_models[viewer_model]);
    mat_pop();

    step = 1;
    if (held & PAD_BUTTON2) {
        if (held & PAD_BUTTON1) {
            viewer_model -= step;
            if (viewer_model < 0)
                viewer_model = viewer_model_count - 1;
        }
        if (held & PAD_BUTTON3) {
            viewer_model += step;
            if (viewer_model >= viewer_model_count)
                viewer_model = 0;
        }
    } else {
        if (pressed & PAD_BUTTON1) {
            viewer_model -= step;
            if (viewer_model < 0)
                viewer_model = viewer_model_count - 1;
        }
        if (pressed & PAD_BUTTON3) {
            viewer_model += step;
            if (viewer_model >= viewer_model_count)
                viewer_model = 0;
        }
    }
    if (viewer_model < 0)
        viewer_model = 0;
    TURN(held);

    text_locate(2, 1);
    text_printf("POLYGON VIEWER");
    text_locate(10, 10);
    text_printf("%6d ", viewer_model);
    text_locate(40, 4);
    text_printf("Texture");
    text_locate(40, 6);
    text_printf("Bank :%6d ", viewer_texture_bank);
    text_locate(40, 7);
    text_printf("2P 1B<->3B");
    text_locate(40, 8);
    text_printf("2P 1B+2B or 3B+2B load");
    if (bank_pressed & PAD_BUTTON1) {
        viewer_texture_bank--;
        if (viewer_texture_bank < 0)
            viewer_texture_bank = 0;
    }
    if (bank_pressed & PAD_BUTTON3)
        viewer_texture_bank++;
    if (bank_pressed & PAD_BUTTON2) {
        if (bank_held & (PAD_BUTTON1 | PAD_BUTTON3)) {
            text_locate(40, 10);
            text_printf("LOADING...");
            stage_graphics_load(viewer_texture_bank + 1);
            text_locate(40, 10);
            text_printf("          ");
        }
    }
}

void viewer_show_animations(void)
{
    s32 held = pads[0].held;
    s32 pressed = pads[0].pressed;

    mat_push_unit();
    mat_rotate_x(viewer_pitch);
    mat_rotate_y(viewer_yaw);
    if (anim_viewer_frames[viewer_animation][viewer_pattern] != NO_MODEL)
        model_draw(anim_viewer_frames[viewer_animation][viewer_pattern]);
    mat_pop();
    TURN(held);
    if ((pressed & PAD_BUTTON1) || (held & PAD_BUTTON2)) {
        if (anim_viewer_frames[viewer_animation][++viewer_pattern] == NO_MODEL)
            viewer_pattern = 0;
    }
    if (pressed & PAD_BUTTON3) {
        viewer_pattern = 0;
        if (anim_viewer_frames[++viewer_animation] == 0)
            viewer_animation = 0;
    }

    text_locate(2, 1);
    text_printf("ANIM DISP");
    text_locate(10, 10);
    text_printf("Pattern.%d  ", viewer_pattern);
    text_locate(10, 11);
    text_printf("Anim no.%d  ", viewer_animation);
}

void viewer_show_shapes(void)
{
    s32 held = pads[0].held;
    s32 pressed = pads[0].pressed;
    s32 step;

    mat_push_unit();
    mat_rotate_x(viewer_pitch);
    mat_rotate_y(viewer_yaw);
    if (shape_addresses[viewer_shape])
        node_draw_model(shape_addresses[viewer_shape], 0, 0);
    mat_pop();

    step = 1;
    if (held & PAD_BUTTON2) {
        if (held & PAD_BUTTON1) {
            viewer_shape -= step;
            if (viewer_shape < 0)
                viewer_shape = shape_count - 1;
        }
        if (held & PAD_BUTTON3) {
            viewer_shape += step;
            if (viewer_shape >= shape_count)
                viewer_shape = 0;
        }
    } else {
        if (pressed & PAD_BUTTON1) {
            viewer_shape -= step;
            if (viewer_shape < 0)
                viewer_shape = shape_count - 1;
        }
        if (pressed & PAD_BUTTON3) {
            viewer_shape += step;
            if (viewer_shape >= shape_count)
                viewer_shape = 0;
        }
    }
    TURN(held);

    text_locate(2, 1);
    text_printf("RAMPOLY VIEWER");
    text_locate(10, 10);
    text_printf("%d / %d  ", viewer_shape, shape_count);
}

void viewer_show_bosses(void)
{
    s32 held = pads[0].held;
    s32 pressed = pads[0].pressed;
    s32 last;

    if (boss_list == 0)
        message_send(boss_create_id(0.0f, 0.0f, 0.0f, 0, 0, 0, 0, viewer_boss),
            MESSAGE_PUSH_MODE, 4)->value = 0;
    if (held & PAD_BUTTON2) {
        viewer_active = 1;
        viewer_text_shown = 1;
    } else {
        viewer_active = 0;
        viewer_text_shown = 0;
    }

    last = viewer_boss;
    if (pressed & PAD_BUTTON1) {
        viewer_boss--;
        if (viewer_boss < 0)
            viewer_boss = boss_kind_count - 1;
    }
    if (pressed & PAD_BUTTON3) {
        viewer_boss++;
        if (viewer_boss >= boss_kind_count)
            viewer_boss = 0;
    }
    if (viewer_boss < 0)
        viewer_boss = 0;
    if (last != viewer_boss) {
        boss_list->flags |= ACTOR_REMOVE;
        message_send(boss_create_id(0.0f, 0.0f, 0.0f, 0, 0, 0, 0, viewer_boss),
            MESSAGE_PUSH_MODE, 4)->value = 0;
    }

    viewer_boss_angle += 128;
    player_position.x = sin_angle(viewer_boss_angle) * 100.0f;
    player_position.z = -cos_angle(viewer_boss_angle) * 100.0f;
    player_position.y = sin_angle(viewer_boss_angle * 2.3) * 30.0f + 30.0f;
    boss_list->eye = player_position;
    mat_push_unit();
    TRANSLATE(player_position);
    mat_scale(3.0f, 3.0f, 3.0f);
    node_draw_model(shape_addresses[SHAPE_ORANGE_BALL], 0, 0);
    mat_pop();
    {
        Vec down = { 0.0f, -1.0f, 0.0f };
        s32 pitch = (axes[5].middle - 128) * 256;
        s32 yaw = (axes[7].middle - 128) * 256;

        mat_push_unit();
        mat_rotate_y(yaw);
        mat_rotate_x(pitch);
        mat_apply(down, &light.direction);
        mat_apply(down, &light.enemy_direction);
        mat_pop();
    }

    text_locate(2, 1);
    text_printf("BOSS VIEWER");
    text_locate(10, 10);
    text_printf("%6d ", viewer_boss);
}

void viewer_play_sounds(void)
{
    s32 pressed = pads[0].pressed;
    s32 number;

    if (pressed & PAD_UP)
        viewer_sound--;
    if (pressed & PAD_LEFT)
        viewer_sound_bank--;
    if (pressed & PAD_DOWN)
        viewer_sound++;
    if (pressed & PAD_RIGHT)
        viewer_sound_bank++;
    if (viewer_sound < 0)
        viewer_sound = 0;
    if (viewer_sound_bank < 0)
        viewer_sound_bank = 0;
    number = SOUND_PLAY + viewer_sound_bank * 256 + viewer_sound;
    if (pressed & PAD_BUTTON1)
        sound_command(number);
    if (pressed & PAD_BUTTON2)
        sound_command(SOUND_STOP_ALL);

    text_locate(2, 1);
    text_printf("Sound Disp ");
    text_locate(10, 10);
    text_printf("Sound No.%x  ", number);
}
