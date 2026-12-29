#include "translate.h"
#include "camera.h"
#include "light.h"
#include "game.h"
#include "layer.h"
#include "enemy.h"
#include "render.h"

typedef struct {
    u16 visible;
    u16 follows_explosion;
    u16 color;
    u16 fog_color;
    f32 reach;
} Spotlight;

extern s32 light_preset;
extern Vec light_view_direction;
extern Spotlight spotlight;

Light light_presets[] = {
    { /* LIGHT_DEFAULT */
        { 0.0f, -0.923875f, 0.382683f }, 0.7f, 0.5f,
        { 0.0f, -0.923875f, 0.382683f }, 1.0f, 0.7f,
        0, 0, 0.0f, 0, 0, 0,
    },
    { /* LIGHT_TEST_1 */
        { 0.0378f, -0.8577286f, -0.512624f }, 1.0f, 0.3f,
        { 0.0378f, -0.8577286f, -0.512624f }, 1.0f, 0.7f,
        fog_attract, 0, 0.0f, 0, 0, 0,
    },
    { /* LIGHT_TEST_2 */
        { 0.0f, -0.923875f, -0.382683f }, 0.3f, 0.1f,
        { 0.0f, 0.923875f, -0.382683f }, 1.0f, 0.7f,
        0, SUN_IN_VIEW | ENEMY_LIGHT_IN_VIEW, 0.5f, 0, 0, 0,
    },
    { /* LIGHT_YOSEMITE */
        { 0.0378f, -0.8577286f, -0.512624f }, 1.0f, 0.16f,
        { 0.0378f, -0.8577286f, -0.512624f }, 1.0f, 0.7f,
        fog_yosemite, 0, 0.5f, 0, 0, 0,
    },
    { /* LIGHT_LOS_ANGELES */
        { -0.1614667f, -0.7179118f, 0.6771491f }, 0.81f, 0.81f,
        { -0.1614667f, -0.7179118f, 0.6771491f }, 1.0f, 0.7f,
        fog_los_angeles, 0, 0.0f, 0, 0, 0,
    },
    { /* LIGHT_LAS_VEGAS */
        { 0.0f, -0.923875f, -0.382683f }, 1.0f, 0.9f,
        { 0.0f, -0.923875f, 0.382683f }, 1.0f, 0.8f,
        0, SUN_IN_VIEW | ENEMY_LIGHT_IN_VIEW, 0.5f, 0, 0, 0,
    },
    { /* LIGHT_LOS_ANGELES_BOSS */
        { -0.1614667f, -0.7179118f, 0.6771491f }, 0.81f, 0.81f,
        { 0.226418f, -0.3514f, 0.9083f }, 0.9f, 0.15f,
        fog_los_angeles, ENEMY_LIGHT_IN_VIEW, 0.0f, 0, 0, 0,
    },
    { /* LIGHT_YOSEMITE_BOSS */
        { 0.0378f, -0.8577286f, -0.512624f }, 1.0f, 0.16f,
        { 0.8912532f, 0.0835793f, 0.4569496f }, 0.8476562f, 0.1523437f,
        fog_yosemite, SUN_IN_VIEW, 0.5f, 0, 0, 0,
    },
    { /* LIGHT_LAS_VEGAS_BOSS */
        { 0.0f, -0.923875f, -0.382683f }, 1.0f, 0.9f,
        { -0.117f, 0.824f, 0.554f }, 0.9f, 0.05f,
        0, SUN_IN_VIEW | ENEMY_LIGHT_IN_VIEW, 0.5f, 0, 0, 0,
    },
    { /* LIGHT_ALCATRAZ */
        { 0.6836367f, -0.3053264f, 0.6628358f }, 1.0f, 0.7f,
        { 0.6836367f, -0.3053264f, 0.6628358f }, 1.0f, 0.7f,
        fog_alcatraz, 0, 0.5f, 0, 0, 0,
    },
    { /* LIGHT_VALLEY_OF_FIRE */
        { -0.1614667f, -0.7179118f, 0.6771491f }, 0.95f, 0.6f,
        { -0.1614667f, -0.7179118f, 0.6771491f }, 0.95f, 0.6f,
        fog_valley_of_fire, 0, 0.5f, 0, 0, 0,
    },
    { /* LIGHT_YOSEMITE_START */
        { 0.0378f, -0.8577286f, -0.512624f }, 1.0f, 0.75f,
        { 0.0378f, -0.8577286f, -0.512624f }, 1.0f, 0.8f,
        0, 0, 0.5f, 0, 0, 0,
    },
    { /* LIGHT_UNUSED */
        { 0.6836367f, -0.3053264f, 0.6628358f }, 1.0f, 0.7f,
        { 0.6836367f, -0.3053264f, 0.6628358f }, 1.0f, 0.7f,
        fog_spare, 0, 0.5f, 0, 0, 0,
    },
};

/* One row for each stage number */
Spotlight spotlight_presets[] = {
    { 0, 1, 0, 0, 0.0f },
    { 0, 0, 0, 0, 0.0f },
    { 1, 1, SPOT_RED, SPOT_YELLOW, 2.0f },
    { 0, 0, 0, 0, 0.0f },
    { 0, 0, 0, 0, 0.0f },
    { 1, 1, SPOT_YELLOW, SPOT_RED, 3.0f },
    { 1, 1, SPOT_RED, SPOT_RED, 3.0f },
};

void light_select(s32 preset)
{
    light_preset = preset;
    light = light_presets[preset];
    spotlight = spotlight_presets[stage_number];
    fog_reset();
    fog_locked = 0;
}

void layer_set_light(const Vec *direction, f32 strength, s32 ambient)
{
    Layer *viewport = layer_get();

    viewport->sun_z = -direction->z;
    viewport->sun_x = -direction->x;
    viewport->sun_y = direction->y;
    viewport->sun_intensity = strength;
    viewport->ambient = ambient;
}

f32 light_update(void)
{
    s32 color;
    Vec sun;
    Vec enemy_light;
    f32 strength;
    s32 ambient;
    s32 reach;

    if (light.view & SUN_IN_VIEW) {
        sun = light.direction;
    } else {
        mat_apply(light.direction, &sun);
    }
    light_view_direction = sun;
    if (light.view & ENEMY_LIGHT_IN_VIEW) {
        enemy_light = light.enemy_direction;
    } else {
        mat_apply(light.enemy_direction, &enemy_light);
    }

    SELECT_LAYER(enemy_layer_hit);
    strength = light.enemy_strength;
    ambient = light.enemy_ambient * 256.0f - light.dark - light.flash * light.flash_strength;
    if (ambient < 0) {
        ambient = 0;
    }
    if (ambient > 255) {
        ambient = 255;
    }
    if (light_halved) {
        ambient /= 2;
        strength /= 2.0f;
    }
    strength += light.dark / 32.0;
    if (strength > 1.0f) {
        strength = 1.0f;
    }
    layer_set_sun(0.0f, 0.0f, 1.0f, strength, ambient);

    /* An explosion lights the enemies with a flickering spot. */
    if (enemy_layer_hit != world_layer && light.spot_time > 0) {
        if (light.spot_time > 8) {
            reach = 8;
        } else if (light.spot_time < 4) {
            reach = 0;
        } else {
            reach = light.spot_time;
        }
        if (light.spot_time & 3) {
            color = SPOT_YELLOW;
        } else {
            color = SPOT_RED;
        }
        layer_set_spotlight(color, color, 12, 8, 256.0f, 248.0f, 10.0f, reach * 40.0f);
    }

    SELECT_LAYER(enemy_layer_normal);
    strength = light.enemy_strength;
    ambient = (light.enemy_ambient + 0.2) * 256.0 - light.dark - light.flash * light.flash_strength / 2.0f;
    if (ambient < 0) {
        ambient = 0;
    }
    if (ambient > 255) {
        ambient = 255;
    }
    if (light_halved) {
        ambient /= 2;
        strength /= 2.0f;
    }
    layer_set_light(&enemy_light, strength, ambient);

    SELECT_LAYER(overlay_layer);
    layer_set_sun(0.0f, 0.0f, 1.0f, 1.0f, 160);

    SELECT_LAYER(world_layer);
    strength = light.strength;
    if (sun.z > 0.3) {
        ambient = light.ambient * 256.0f + light.flash * light.flash_strength;
    } else {
        ambient = light.ambient * 256.0f - (sun.z - 0.3) * 64.0 * light.ambient
            + light.flash * light.flash_strength;
    }
    if (ambient > 255) {
        ambient = 255;
    }
    if (ambient < 0) {
        ambient = 0;
    }
    layer_set_light(&sun, strength, ambient);
    SELECT_LAYER(layer_extra);
    layer_set_light(&sun, strength, ambient);

    SELECT_LAYER(world_layer);
    if (spotlight.follows_explosion != 0 && explosion_glow_time > 2) {
        if (explosion_glow_position.y < camera.position.y) {
            Vec unused;
            Vec position;
            Vec view_line;
            Vec up = { 0.0f, 1.0f, 0.0f };
            f32 scale;
            f32 x;
            f32 y;
            f32 zoom;
            f32 width;
            f32 height;

            mat_push_empty();
            mat_load(&camera.matrix);
            mat_apply(explosion_glow_position, &position);
            mat_pop();
            view_line = vec_unit(&position);
            mat_push_unit();
            mat_rotate_x(-camera.rotation.x);
            mat_apply(up, &up);
            mat_pop();
            if (position.z > 1.0f) {
                zoom = tan_angle(camera.zoom * 0.2618 * 32768.0 / 3.14159265);
                scale = 0.55 / (light.ambient + 0.5);
                x = position.x * 192.0f / (zoom * position.z) + 246.0f;
                y = -position.y * 192.0f / (zoom * position.z) + 192.0f - scale * 10.0f;
                width = 829440.0 / (zoom * position.z) / (explosion_glow_time + 20) * scale;
                height = width * (0.4 - vec_dot(&view_line, &up)) / 1.4;
                if (height > 0.0f) {
                    width = 2048.0f / width;
                    height = 2048.0f / height;
                    layer_set_spotlight(SPOT_YELLOW, SPOT_RED, height, width, y, x, 10.0f,
                                        explosion_glow_time * position.z / 16.0);
                }
            }
        } else {
            explosion_glow_time = 0;
        }
    } else if (spotlight.visible != 0) {
        layer_set_spotlight(spotlight.color, spotlight.fog_color, 8, 5, 296.0f, 248.0f, 10.0f,
                            spotlight.reach);
    }

    if (!(game_flags & GAME_STOP_PLAYERS)) {
        if (light.flash > 0) {
            light.flash -= 2;
        } else if (light.flash < 0) {
            light.flash++;
        }
        if (light.dark > 0) {
            light.dark--;
        } else if (light.dark < 0) {
            light.dark++;
        }
        if (light.spot_time > 0) {
            light.spot_time--;
        } else if (light.spot_time < 0) {
            light.spot_time++;
        }
        if (explosion_glow_time > 0) {
            explosion_glow_time--;
        }
    }
    return sun.z;
}

/* Gives the background picture the fog of this distance. */
void fog_set_background(f32 distance)
{
    Layer *viewport = layer_get();
    s32 amount;

    distance *= viewport->fog_density;
    distance *= 256.0f;
    amount = distance;
    if (amount > 256)
        amount = 255;
    if (amount < 0)
        amount = 0;
    viewport->scroll_fog = amount;
}

void fog_update(void)
{
    if (fog_locked)
        return;
    if (light.fog && debug_freeze == 0) {
        SELECT_LAYER(layer_extra);
        fog_run(light.fog, &camera.position, &camera_direction);
        SELECT_LAYER(world_layer);
        fog_run(light.fog, &camera.position, &camera_direction);
    } else {
        layer_set_fog(0, 0, 0, 0.0f, 255, 0);
    }
}
