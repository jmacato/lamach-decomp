#include "translate.h"
#include "player.h"
#include "pad.h"
#include "movie.h"
#include "image.h"
#include "screen.h"
#include "sound.h"
#include "stage.h"
#include "tiles.h"
#include "rom/scroll.h"

#define STAGES 5

#define SCREEN_ROWS 50
#define ROW_LINES 8

#define SCROLL_END 3190
#define ROLL_FRAMES 3750

/* A part of the staff roll picture. It enters the screen when the roll comes to line. */
typedef struct {
    s32 line;
    s32 row;
    s32 rows;
    s32 unused;
} RollBlock;

extern s32 staff_roll_ending;
extern u16 image_staff_roll;
extern s32 staff_roll_scroll_fine;
extern s32 staff_roll_screen_row;
extern s32 staff_roll_scroll;
extern s32 staff_roll_time;

void staff_roll_set_ending(s32 ending)
{
    staff_roll_ending = ending;
}

void staff_roll_image_load(void)
{
    rom_bank_select(BANK_SCROLL);
    image_staff_roll = image_load(picture_staff_credits);
}

s32 staff_roll_stage_order[] = {
    STAGE_LOS_ANGELES, STAGE_ALCATRAZ, STAGE_LAS_VEGAS, STAGE_YOSEMITE, STAGE_VALLEY_OF_FIRE,
};

void staff_roll_start(void)
{
    s32 i, completed;

    tile_page_clear();
    image_free_all();
    plane_set_mode(LAYER_FRONT, 0, 1, -1);
    plane_set_mode(LAYER_BACK, 0, 1, -1);
    plane_pair_set_color(1, 0, 0, 0);
    plane_pair_set_color(4, 0, 0, 0);
    staff_roll_image_load();
    staff_roll_time = staff_roll_scroll = staff_roll_scroll_fine = 0;
    movie_start(MOVIE_ENDING);

    for (i = 0, completed = 0; i < STAGES; i++) {
        if (stage_is_completed(staff_roll_stage_order[i]))
            completed++;
    }
    if (completed == STAGES)
        sound_play_music(BGM_RESULT_ALL_STAGES);
    else
        sound_play_music(BGM_RESULT);
}

const RollBlock staff_roll_blocks[] = {
    { 392, 0, 7, 0 },
    { 544, 12, 5, 0 },
    { 624, 121, 5, 0 },
    { 744, 17, 5, 0 },
    { 800, 22, 13, 0 },
    { 984, 35, 5, 0 },
    { 1056, 40, 8, 0 },
    { 1136, 48, 5, 0 },
    { 1208, 53, 8, 0 },
    { 1288, 61, 5, 0 },
    { 1360, 66, 11, 0 },
    { 1512, 77, 5, 0 },
    { 1632, 82, 8, 0 },
    { 1720, 90, 13, 0 },
    { 1856, 103, 8, 0 },
    { 1944, 111, 5, 0 },
    { 2064, 116, 5, 0 },
    { 2184, 126, 5, 0 },
    { 2240, 131, 13, 0 },
    { 2424, 144, 5, 0 },
    { 2480, 149, 10, 0 },
    { 2576, 159, 5, 0 },
    { 2672, 164, 6, 0 },
    { 2768, 170, 3, 0 },
    { 2800, 173, 3, 0 },
    { 2984, 7, 5, 0 },
    { 3064, 176, 6, 0 },
    { 3272, 182, 9, 0 },
    { 3424, 191, 8, 0 },
    { 0, 0, 0, 0 },
};

/* Returns 1 at the end of the staff roll. */
s32 staff_roll_run(void)
{
    const RollBlock *block;
    s32 i, skip, row, rows;

    staff_roll_scroll_fine = (staff_roll_scroll - 1) & (ROW_LINES - 1);
    plane_scroll(LAYER_BACK, 0, (u16)staff_roll_scroll_fine);
    movie_ending_run();

    for (i = 0; staff_roll_blocks[i].line; i++) {
        block = &staff_roll_blocks[i];
        if (staff_roll_scroll - block->rows * ROW_LINES < block->line
            && staff_roll_scroll + SCREEN_ROWS * ROW_LINES > block->line) {
            staff_roll_screen_row = block->line / ROW_LINES - staff_roll_scroll / ROW_LINES;
            skip = staff_roll_screen_row < 0 ? -staff_roll_screen_row : 0;
            row = block->row + skip;
            rows = block->rows - skip;
            if (rows + staff_roll_screen_row >= SCREEN_ROWS)
                rows = SCREEN_ROWS - staff_roll_screen_row;
            if (rows > 0)
                image_draw_part(BACK_COLUMN, staff_roll_screen_row >= 0 ? staff_roll_screen_row : 0, 0, row,
                    SCREEN_COLUMNS, rows, image_staff_roll);
        }
    }

    if (staff_roll_time > ROLL_FRAMES) {
        image_free_all();
        return 1;
    }

    if ((pads[0].pressed & PAD_START) && (players[0].flags & PLAYER_PLAYING)) {
        if (!(players[0].flags & PLAYER_OUT)) {
            image_free_all();
            return 1;
        }
    }
    if ((pads[1].pressed & PAD_START) && (players[1].flags & PLAYER_PLAYING)) {
        if (!(players[1].flags & PLAYER_OUT)) {
            image_free_all();
            return 1;
        }
    }

    if (staff_roll_scroll < SCROLL_END)
        staff_roll_scroll++;
    staff_roll_time++;
    return 0;
}
