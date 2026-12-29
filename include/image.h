#ifndef IMAGE_H
#define IMAGE_H

#include "types.h"
#include "result.h"

/*
 * The offsets count from the start of the image.
 * With IMAGE_BLOCKS, pairs of u16 (length, step) follow the header.
 */
typedef struct {
    u16 magic;
    u16 flags;
    u16 tiles;
    u16 colors;
    u16 width;
    u16 height;
    s32 tile_data;
    s32 cells;
    s32 color_data;
    s32 palette;
    s32 next;
} Image;

/* A picture file in the program. It starts at an address that is not a multiple of 4. */
#define IMAGE_FILE(halfwords) ((const Image *)(halfwords))

#define IMAGE_MAGIC 0x4D33

#define IMAGE_DATA(image, offset) ((void *)((u8 *)(image) + (offset)))

/* The flags of an image. */
#define IMAGE_256_COLORS 1
#define IMAGE_PACKED 8
#define IMAGE_BLOCKS 16

typedef struct { u32 : 2, buttons : 2, y : 2, x : 2; } TrackballInput;

#define TRACKBALL ((TrackballInput *)0xFE100004)

extern const u16 picture_digits_current_total_red[];
extern const u16 picture_digits_small_current_total[];
extern const u16 australian_version_image[];
extern const u16 total_ranking_image[];
extern const u16 rank_1st_image[];
extern const u16 rank_2nd_image[];
extern const u16 rank_3rd_image[];
extern const u16 rank_4th_image[];
extern const u16 rank_5th_image[];
extern const u16 rank_6th_image[];
extern const u16 rank_7th_image[];
extern const u16 rank_8th_image[];
extern const u16 rank_9th_image[];
extern const u16 rank_10th_image[];
extern u16 image_first_tile;
extern u16 image_next_tile;
extern s32 tile_page_whole;

extern void screen_images_reset(void);
extern s32 number_split(s32 value);
extern u16 *number_digits_get(void);
extern void game_over_image_load(void);
extern void letter_image_load(void);
extern void credit_images_load(void);
extern void cover_image_load(void);
extern void total_rank_images_load(void);
extern void play_images_load(void);
extern void score_draw(s32 x, s32 y, s32 value, s32 right);
extern void time_draw(s32 x, s32 y, f32 time);
extern void lives_draw(s32 left, s32 x, s32 y, s32 count, s32 unused);
extern void continue_countdown_draw(s32 x, s32 y, s32 number);
extern void player_over_draw(s32 x, s32 y);
extern void continue_side_draw(s32 x, s32 y);
extern void press_start_draw(s32 x, s32 y);
extern void insert_coin_draw(s32 x, s32 y);
extern void insert_more_coins_draw(s32 x, s32 y);
extern void credits_draw(s32 x, s32 y, s32 player);
extern void recover_text_draw(s32 x, s32 y, s32 frame);
extern void game_over_draw();
extern void bonus_popup_start();
extern void stage_result_draw(StageResult *first, StageResult *second, s32 time, s32 unused, s32 gunners);
extern void final_result_draw(FinalResult *first, FinalResult *second, s32 time, s32 unused, s32 gunners);
extern void points_line_draw(s32 x, s32 y, s32 value, s32 factor, u16 *digits);
extern void mission_complete_draw(s32 x, s32 y);
extern void mission_failed_draw(s32 x, s32 y);
extern void try_next_stage_draw(s32 x, s32 y);
extern void time_is_up_draw(s32 x, s32 y);
extern void stage_title_draw(s32 x, s32 y);
extern void stage_text_draw(s32 x, s32 y, s32 stage, s32 count);
extern void letter_image_draw(s32 x, s32 y, s32 letter, s32 row);
extern void cover_draw();
extern void ready_draw(s32 x, s32 y);
extern void fire_draw(s32 x, s32 y);
extern void warning_draw(s32 x, s32 y, s32 time);
extern void noise_draw();
extern void life_gauge_draw();
extern void subtitle_draw(s32 x, s32 y, s32 unused, s32 n, s32 time);
extern void combo_draw(s32 x, s32 y, s32 number, s32 row);
extern void total_rank_draw(s32 n);

extern void trackball_read_speed(f32 *speed_x, f32 *speed_y, s32 *held, s32 *pressed);
extern void gamma_load(s32 bright);
extern void image_free_all(void);
extern void tile_page_clear(void);
extern void tile_page_swap(void);
extern void tile_page_upload(void);
extern void image_init(void);
extern u16 image_load(const Image *file);
extern void image_draw(u16 x, u16 y, u16 number);
extern void image_draw_part(u16 x, u16 y, u16 left, u16 top, u16 columns, u16 rows, u16 number);
extern void font_init(void);

extern void palette_animation_init();
extern void palette_animation_run(void);
#endif
