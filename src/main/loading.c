#include "translate.h"
#include "game.h"
#include "image.h"
#include "stage.h"
#include "rom/scroll.h"
#include "vector.h"

/* The last frame of each step of the loading screen. */
enum {
    SHAPES_END = 20,
    SONGS_END = 30,
    LINE_2_END = 70,
    LINE_3_END = 100,
    SCROLL_END = 119
};

#define BAR_CELLS 120
#define CELLS_PER_ROW 27
#define CELLS_ON_TOP 13
#define SOUND_TAIL 30

extern s32 loading_sound_length;
extern s32 loading_title_image;
extern s32 loading_line_1_image;
extern s32 loading_line_2_image;
extern s32 loading_line_3_image;
extern s32 loading_done_image;
extern s32 loading_busy_image;
extern s32 loading_ready_image;
extern s32 loading_cell_reached_image;
extern s32 loading_cell_done_image;
extern s32 loading_cell_ahead_image;

s32 loading_bar_draw(s32 time, s32 length)
{
    s32 i, done, x, y;

    time -= 40;
    length -= 70;
    if (length <= 0)
        length = 0;
    time = MIN(time, length);
    done = time * BAR_CELLS / length;

    for (i = 0; i < BAR_CELLS; i++) {
        if (time < i / 2)
            break;

        x = i / CELLS_PER_ROW;
        y = i % CELLS_PER_ROW;
        if (y < CELLS_ON_TOP) {
            x = x * 12;
            y = y * 2;
        } else {
            x = (x * 2 + 1) * 6;
            y = (CELLS_PER_ROW - 1 - y) * 2 - 1;
        }

        if (time < i)
            image_draw(x + 6, y + 17, loading_cell_ahead_image);
        else if (i < done)
            image_draw(x + 6, y + 17, loading_cell_done_image);
        else
            image_draw(x + 6, y + 17, loading_cell_reached_image);
    }
    return time < length;
}

s32 loading_screen_run(s32 time)
{
    s32 y;

    credit_image_set = 0;
    if (time == 0) {
        rom_bank_select(BANK_SCROLL);
        image_free_all();
        loading_title_image = image_load(picture_system_initializing);
        loading_line_1_image = image_load(picture_system_phase_1_execute);
        loading_line_2_image = image_load(picture_system_phase_2_execute);
        loading_line_3_image = image_load(picture_system_phase_3_execute);
        loading_done_image = image_load(picture_system_completed);
        loading_busy_image = image_load(picture_system_proceeding);
        loading_ready_image = image_load(picture_system_initialization_complete);
        loading_cell_reached_image = image_load(picture_system_proceeding_small);
        loading_cell_done_image = image_load(picture_system_completed_small);
        loading_cell_ahead_image = image_load(picture_system_checking_small);
        loading_sound_length = 0;
    }

    if (time < LINE_3_END) {
        image_draw(4, 8, loading_title_image);
        image_draw(6, 18, loading_line_1_image);
        if (time < SONGS_END)
            image_draw(44, 18, loading_busy_image);
        else
            image_draw(44, 18, loading_done_image);
        if (time > SONGS_END) {
            image_draw(6, 24, loading_line_2_image);
            if (time < LINE_2_END)
                image_draw(44, 24, loading_busy_image);
            else
                image_draw(44, 24, loading_done_image);
        }
        if (time > LINE_2_END) {
            image_draw(6, 30, loading_line_3_image);
            image_draw(44, 30, loading_busy_image);
        }
    } else {
        image_draw(4, 4, loading_title_image);
        if (time < SCROLL_END) {
            y = LINE_3_END + 30 - time;
            image_draw(6, y, loading_line_3_image);
            image_draw(44, y, loading_busy_image);
        } else if (texture_list_sent_count() < loading_sound_length - SOUND_TAIL) {
            image_draw(6, 11, loading_line_3_image);
            if (loading_bar_draw(texture_list_sent_count(), loading_sound_length - SOUND_TAIL))
                image_draw(44, 11, loading_busy_image);
            else
                image_draw(44, 11, loading_done_image);
        } else {
            image_draw(0, 24, loading_ready_image);
        }
    }

    if (time != 0) {
        if (time < SHAPES_END) {
            shapes_create_step(time - 1);
        } else if (time < SONGS_END) {
            texture_list_prepare(time - SHAPES_END);
        } else if (time == SONGS_END) {
            loading_sound_length = stage_graphics_load(0);
        } else if (!texture_list_position()) {
            image_free_all();
            return 1;
        }
    }
    return 0;
}
