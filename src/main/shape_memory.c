#include "translate.h"
#include "light.h"
#include "movie.h"
#include "render.h"
#include "viewer.h"

#define SHAPE_MEMORY_START 2048
#define TRAIL_STEPS 40
#define MIX(from, to) ((TRAIL_STEPS - i) * (from) / 40.0 + i * (to) / 40.0)

extern s32 shape_memory_kept;

extern s32 shape_create_backdrop();
extern s32 shape_create_trail();
extern s32 shape_create_disc();
extern s32 shape_create_spot();
extern s32 shape_create_wall();
extern s32 shape_create_floor();
extern s32 shape_create_beam();

void shape_memory_reset(void)
{
    shape_memory_next = SHAPE_MEMORY_START;
}

void shape_memory_release(void)
{
    shape_memory_next = shape_memory_kept;
}

s32 shape_upload(const void *data, s32 size)
{
    s32 address;

    if (model_limit == 0)
        return 0;
    address = shape_memory_next;
    polygons_send(data, address, size);
    shape_memory_next += size;
    return address;
}

s32 shapes_create_step(s32 step)
{
    s32 i;
    f32 red;
    f32 green;
    f32 blue;

    if (step == 0) {
        shape_addresses[SHAPE_BACKDROP] = shape_create_backdrop(0, 0, 0.1, 0.32, 0.63);
        shape_addresses[SHAPE_YELLOW_CUBE] = shape_create_yellow_cube();
        shape_addresses[SHAPE_CYAN_CUBE] = shape_create_cyan_cube();
    } else if (step == 1) {
        shape_addresses[SHAPE_GREEN_BALL] = shape_create_green_ball();
        shape_addresses[SHAPE_ORANGE_BALL] = shape_create_orange_ball();
        shape_addresses[SHAPE_RED_BALL] = shape_create_red_ball();
        shape_addresses[SHAPE_CREAM_BALL] = shape_create_cream_ball();
        shape_addresses[SHAPE_RED_FLOOR] = shape_create_floor(0.7, 0.2, 0.2);
        shape_addresses[SHAPE_GRAY_WALL] = shape_create_wall(0.55, 0.55, 0.5);
        shape_addresses[SHAPE_GRAY_FLOOR] = shape_create_floor(0.3, 0.3, 0.4);
    } else if (step == 2) {
        shape_addresses[SHAPE_GREEN_FLOOR] = shape_create_floor(0.4, 0.6, 0.3);
        shape_addresses[SHAPE_BLUE_FLOOR] = shape_create_floor(0.2, 0.3, 0.5);
        shape_addresses[SHAPE_RED_SPOT] = shape_create_spot(1.0, 0.0, 0.0, 0.1, 16);
        shape_addresses[SHAPE_DARK_RED_FLOOR] = shape_create_floor(0.4, 0.1, 0.1);
    } else if (step == 3) {
    } else if (step == 4) {
        for (i = 1; i <= TRAIL_STEPS; i++) {
            red = MIX(1.0, 1.0);
            green = MIX(1.0, 0.1);
            blue = MIX(0.2, 0.0);
            shape_addresses[SHAPE_ORANGE_TRAIL + i - 1] = shape_create_trail(red, green, blue, 32, i - 1);
        }
    } else if (step == 5) {
        for (i = 1; i <= TRAIL_STEPS; i++) {
            red = MIX(0.4, 0.0);
            green = MIX(1.0, 0.4);
            blue = MIX(0.7, 1.0);
            shape_addresses[SHAPE_BLUE_TRAIL + i - 1] = shape_create_trail(red, green, blue, 32, i - 1);
        }
    } else if (step == 6) {
        shape_addresses[SHAPE_BLUE_BEAM] = shape_create_beam(0.2, 0.5, 1.0, 32);
        shape_addresses[SHAPE_ORANGE_BEAM] = shape_create_beam(1.0, 0.5, 0.1, 32);
        shape_addresses[SHAPE_YELLOW_BEAM] = shape_create_beam(1.0, 1.0, 0.0, 32);
        shape_addresses[SHAPE_GREEN_BEAM] = shape_create_beam(0.0, 0.9, 0.1, 32);
    } else if (step == 7) {
        for (i = 1; i <= TRAIL_STEPS; i++) {
            red = MIX(1.0, 0.4);
            green = MIX(1.0, 1.0);
            blue = MIX(0.8, 0.0);
            shape_addresses[SHAPE_GREEN_TRAIL + i - 1] = shape_create_trail(red, green, blue, 32, i - 1);
        }
    } else if (step == 8) {
        for (i = 1; i <= TRAIL_STEPS; i++) {
            red = MIX(1.0, 0.6);
            green = MIX(0.5, 0.0);
            blue = MIX(0.0, 0.0);
            shape_addresses[SHAPE_FLAME + i - 1] = shape_create_disc(red, green, blue, (80 - i) * 0.01, 32);
        }
    } else if (step == 9) {
        shape_addresses[SHAPE_COUNT] = shape_memory_next;
        shape_memory_next = movie_flag_mesh_load(shape_memory_next);
    } else {
        shape_count = SHAPE_COUNT;
        shape_memory_kept = shape_memory_next;
        return 1;
    }
    return 0;
}
