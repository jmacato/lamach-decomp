#include "translate.h"
#include "pad.h"
#include "game.h"
#include "image.h"
#include "render.h"
#include "text.h"

/* A colour and the time until the next key. The key with time 0 is the last one. */
typedef struct {
    u32 color[3];
    u32 length;
} PaletteKey;

typedef struct {
    s32 total;
    PaletteKey *keys;
} PaletteTrack;

/* A track that is not used */
#define WHITE \
    { { 255, 255, 255 }, 1 }, { { 255, 255, 255 }, 1 }, { { 255, 255, 255 }, 1 }, { { 255, 255, 255 }, 1 }, \
    { { 255, 255, 255 }, 1 }, { { 255, 255, 255 }, 1 }, { { 255, 255, 255 }, 1 }, { { 255, 255, 255 }, 1 }, \
    { { 255, 255, 255 }, 1 }, { { 255, 255, 255 }, 0 }

/* The debug page that shows the editor */
#define PAGE_PALETTE_EDIT 15

/* Entries of palette_animations */
enum { SET_LOS_ANGELES, SET_LAS_VEGAS, SET_ALCATRAZ, SET_YOSEMITE, SET_VALLEY_OF_FIRE };

#define COLOR_MAX 255
#define LENGTH_MAX 999
#define REPEAT_TIME 10

/* Buttons of the editor */
#define EDIT_LESS PAD_BUTTON1
#define EDIT_MORE PAD_BUTTON2
#define EDIT_FAST PAD_BUTTON3

/* Columns of the editor. The top row has two buttons, the other rows have a key each. */
enum { COLUMN_RESET, COLUMN_TRACK };
enum { COLUMN_RED, COLUMN_GREEN, COLUMN_BLUE, COLUMN_LENGTH };

#define EDITED_KEY palette_tracks[palette_edit_track].keys[palette_edit_row - 1]

extern u16 palette_times[];
extern u32 palette_colors[];
extern PaletteTrack *palette_tracks;
extern u32 palette_track_count;
extern u16 palette_edit_hold;
extern u16 palette_edit_track;
extern u16 palette_edit_column;
extern u16 palette_edit_row;

void palette_edit(void);

/* The tracks 32 to 63 are the same in all stages. */
PaletteKey palette_common_32[] = { WHITE };

PaletteKey palette_common_33[] = {
    { { 255, 20, 0 }, 5 }, { { 255, 50, 0 }, 5 }, { { 0, 0, 0 }, 5 }, { { 255, 50, 0 }, 0 },
};

PaletteKey palette_common_34[] = {
    { { 100, 100, 255 }, 2 }, { { 100, 255, 255 }, 1 }, { { 0, 0, 255 }, 0 },
};

PaletteKey palette_common_35[] = {
    { { 100, 255, 100 }, 4 }, { { 0, 0, 0 }, 2 }, { { 100, 255, 100 }, 0 },
};

PaletteKey palette_common_36[] = {
    { { 0, 255, 255 }, 1 }, { { 0, 255, 130 }, 12 }, { { 0, 255, 255 }, 0 },
};

PaletteKey palette_common_37[] = { WHITE };
PaletteKey palette_common_38[] = { WHITE };
PaletteKey palette_common_39[] = { WHITE };

PaletteKey palette_common_40[] = {
    { { 255, 255, 255 }, 3 }, { { 16, 16, 128 }, 3 }, { { 0, 0, 0 }, 1 }, { { 255, 255, 255 }, 0 },
};

PaletteKey palette_common_41[] = {
    { { 70, 70, 0 }, 2 }, { { 130, 230, 0 }, 2 }, { { 70, 70, 0 }, 2 }, { { 0, 0, 0 }, 0 },
};

PaletteKey palette_common_42[] = {
    { { 255, 255, 255 }, 5 }, { { 255, 0, 0 }, 1 }, { { 255, 0, 0 }, 5 }, { { 0, 0, 0 }, 3 },
    { { 255, 100, 100 }, 2 }, { { 0, 0, 0 }, 2 }, { { 255, 100, 100 }, 2 }, { { 0, 0, 0 }, 5 },
    { { 255, 255, 255 }, 0 },
};

PaletteKey palette_common_43[] = {
    { { 0, 0, 0 }, 2 }, { { 255, 0, 0 }, 3 }, { { 255, 120, 0 }, 0 },
};

PaletteKey palette_common_44[] = { WHITE };

PaletteKey palette_common_45[] = {
    { { 0, 0, 255 }, 5 }, { { 40, 255, 255 }, 10 }, { { 0, 0, 0 }, 10 }, { { 40, 255, 255 }, 30 },
    { { 0, 0, 0 }, 0 },
};

PaletteKey palette_common_46[] = {
    { { 255, 155, 0 }, 5 }, { { 255, 255, 200 }, 10 }, { { 100, 0, 0 }, 10 }, { { 255, 255, 0 }, 30 },
    { { 100, 0, 0 }, 0 },
};

PaletteKey palette_common_47[] = { WHITE };
PaletteKey palette_common_48[] = { WHITE };
PaletteKey palette_common_49[] = { WHITE };
PaletteKey palette_common_50[] = { WHITE };
PaletteKey palette_common_51[] = { WHITE };
PaletteKey palette_common_52[] = { WHITE };
PaletteKey palette_common_53[] = { WHITE };
PaletteKey palette_common_54[] = { WHITE };
PaletteKey palette_common_55[] = { WHITE };
PaletteKey palette_common_56[] = { WHITE };
PaletteKey palette_common_57[] = { WHITE };
PaletteKey palette_common_58[] = { WHITE };
PaletteKey palette_common_59[] = { WHITE };
PaletteKey palette_common_60[] = { WHITE };
PaletteKey palette_common_61[] = { WHITE };
PaletteKey palette_common_62[] = { WHITE };
PaletteKey palette_common_63[] = { WHITE };

PaletteKey palette_las_vegas_00[] = {
    { { 255, 255, 255 }, 1 }, { { 170, 170, 170 }, 1 }, { { 255, 255, 255 }, 0 },
};

PaletteKey palette_las_vegas_01[] = {
    { { 0, 0, 0 }, 30 }, { { 255, 255, 0 }, 30 }, { { 255, 255, 255 }, 30 }, { { 255, 0, 0 }, 30 },
    { { 0, 0, 0 }, 30 }, { { 0, 255, 255 }, 30 }, { { 255, 255, 255 }, 30 }, { { 0, 255, 0 }, 30 },
    { { 0, 0, 0 }, 30 }, { { 255, 128, 0 }, 30 }, { { 255, 255, 255 }, 30 }, { { 255, 0, 255 }, 30 },
    { { 0, 0, 0 }, 30 }, { { 0, 0, 0 }, 0 },
};

PaletteKey palette_las_vegas_02[] = {
    { { 0, 0, 0 }, 30 }, { { 255, 255, 0 }, 30 }, { { 255, 255, 255 }, 30 }, { { 255, 0, 0 }, 30 },
    { { 0, 0, 0 }, 30 }, { { 0, 255, 255 }, 30 }, { { 255, 255, 255 }, 30 }, { { 0, 255, 0 }, 30 },
    { { 0, 0, 0 }, 30 }, { { 255, 128, 0 }, 30 }, { { 255, 255, 255 }, 30 }, { { 255, 0, 255 }, 30 },
    { { 0, 0, 0 }, 30 }, { { 0, 0, 0 }, 0 },
};

PaletteKey palette_las_vegas_03[] = {
    { { 255, 255, 0 }, 1 }, { { 255, 255, 0 }, 1 }, { { 255, 0, 255 }, 1 }, { { 255, 0, 255 }, 1 },
    { { 255, 255, 0 }, 0 },
};

PaletteKey palette_las_vegas_04[] = {
    { { 0, 255, 0 }, 1 }, { { 255, 255, 0 }, 1 }, { { 0, 255, 0 }, 0 },
};

PaletteKey palette_las_vegas_05[] = {
    { { 0, 0, 255 }, 10 }, { { 0, 255, 255 }, 10 }, { { 0, 0, 255 }, 10 }, { { 255, 255, 255 }, 10 },
    { { 0, 0, 255 }, 0 },
};

PaletteKey palette_las_vegas_06[] = {
    { { 255, 190, 0 }, 20 }, { { 255, 0, 0 }, 5 }, { { 255, 0, 0 }, 20 }, { { 255, 190, 0 }, 0 },
};

PaletteKey palette_las_vegas_07[] = {
    { { 0, 0, 0 }, 30 }, { { 255, 255, 0 }, 210 }, { { 255, 255, 0 }, 10 }, { { 0, 0, 0 }, 10 },
    { { 255, 255, 0 }, 10 }, { { 0, 0, 0 }, 10 }, { { 255, 255, 0 }, 10 }, { { 0, 0, 0 }, 10 },
    { { 0, 0, 0 }, 0 },
};

PaletteKey palette_las_vegas_08[] = {
    { { 0, 0, 0 }, 30 }, { { 0, 0, 0 }, 30 }, { { 255, 255, 0 }, 180 }, { { 255, 255, 0 }, 10 },
    { { 0, 0, 0 }, 10 }, { { 255, 255, 0 }, 10 }, { { 0, 0, 0 }, 10 }, { { 255, 255, 0 }, 10 },
    { { 0, 0, 0 }, 10 }, { { 0, 0, 0 }, 0 },
};

PaletteKey palette_las_vegas_09[] = {
    { { 0, 0, 0 }, 60 }, { { 0, 0, 0 }, 30 }, { { 255, 255, 0 }, 150 }, { { 255, 255, 0 }, 10 },
    { { 0, 0, 0 }, 10 }, { { 255, 255, 0 }, 10 }, { { 0, 0, 0 }, 10 }, { { 255, 255, 0 }, 10 },
    { { 0, 0, 0 }, 10 }, { { 0, 0, 0 }, 0 },
};

PaletteKey palette_las_vegas_10[] = {
    { { 0, 0, 0 }, 90 }, { { 0, 0, 0 }, 30 }, { { 255, 255, 0 }, 120 }, { { 255, 255, 0 }, 10 },
    { { 0, 0, 0 }, 10 }, { { 255, 255, 0 }, 10 }, { { 0, 0, 0 }, 10 }, { { 255, 255, 0 }, 10 },
    { { 0, 0, 0 }, 10 }, { { 0, 0, 0 }, 0 },
};

PaletteKey palette_las_vegas_11[] = {
    { { 0, 0, 0 }, 120 }, { { 0, 0, 0 }, 30 }, { { 255, 255, 0 }, 90 }, { { 255, 255, 0 }, 10 },
    { { 0, 0, 0 }, 10 }, { { 255, 255, 0 }, 10 }, { { 0, 0, 0 }, 10 }, { { 255, 255, 0 }, 10 },
    { { 0, 0, 0 }, 10 }, { { 0, 0, 0 }, 0 },
};

PaletteKey palette_las_vegas_12[] = {
    { { 0, 0, 0 }, 150 }, { { 0, 0, 0 }, 30 }, { { 255, 255, 0 }, 60 }, { { 255, 255, 0 }, 10 },
    { { 0, 0, 0 }, 10 }, { { 255, 255, 0 }, 10 }, { { 0, 0, 0 }, 10 }, { { 255, 255, 0 }, 10 },
    { { 0, 0, 0 }, 10 }, { { 0, 0, 0 }, 0 },
};

PaletteKey palette_las_vegas_13[] = {
    { { 100, 0, 0 }, 10 }, { { 255, 100, 0 }, 20 }, { { 255, 255, 255 }, 20 }, { { 255, 100, 0 }, 10 },
    { { 100, 0, 0 }, 0 },
};

PaletteKey palette_las_vegas_14[] = {
    { { 0, 0, 255 }, 30 }, { { 0, 255, 128 }, 60 }, { { 255, 255, 255 }, 60 }, { { 0, 0, 255 }, 0 },
};

PaletteKey palette_las_vegas_15[] = {
    { { 255, 255, 255 }, 1 }, { { 255, 255, 255 }, 1 }, { { 0, 255, 0 }, 10 }, { { 0, 0, 0 }, 10 },
    { { 0, 255, 0 }, 5 }, { { 255, 255, 255 }, 0 },
};

PaletteKey palette_las_vegas_16[] = {
    { { 255, 255, 255 }, 5 }, { { 255, 150, 0 }, 15 }, { { 255, 0, 0 }, 10 }, { { 75, 0, 0 }, 1 },
    { { 255, 255, 255 }, 0 },
};

PaletteKey palette_las_vegas_17[] = { WHITE };

PaletteKey palette_las_vegas_18[] = {
    { { 255, 255, 255 }, 5 }, { { 255, 225, 180 }, 5 }, { { 255, 255, 255 }, 0 },
};

PaletteKey palette_las_vegas_19[] = {
    { { 255, 230, 0 }, 15 }, { { 0, 0, 0 }, 5 }, { { 200, 150, 0 }, 10 }, { { 255, 230, 0 }, 0 },
};

PaletteKey palette_las_vegas_20[] = {
    { { 255, 220, 0 }, 15 }, { { 0, 0, 0 }, 3 }, { { 0, 0, 0 }, 15 }, { { 255, 220, 0 }, 0 },
};

PaletteKey palette_las_vegas_21[] = {
    { { 0, 0, 0 }, 1 }, { { 255, 0, 0 }, 5 }, { { 150, 0, 0 }, 10 }, { { 50, 0, 0 }, 15 },
    { { 0, 0, 0 }, 4 }, { { 0, 0, 0 }, 0 },
};

PaletteKey palette_las_vegas_22[] = {
    { { 0, 0, 0 }, 1 }, { { 255, 255, 0 }, 5 }, { { 150, 140, 0 }, 10 }, { { 50, 40, 0 }, 15 },
    { { 0, 0, 0 }, 4 }, { { 0, 0, 0 }, 0 },
};

PaletteKey palette_las_vegas_23[] = {
    { { 255, 255, 0 }, 10 }, { { 255, 60, 0 }, 10 }, { { 255, 255, 0 }, 0 },
};

PaletteKey palette_las_vegas_24[] = {
    { { 0, 0, 0 }, 3 }, { { 255, 255, 255 }, 5 }, { { 255, 140, 180 }, 5 }, { { 180, 140, 0 }, 12 },
    { { 0, 0, 0 }, 0 },
};

PaletteKey palette_las_vegas_25[] = {
    { { 255, 255, 255 }, 1 }, { { 255, 255, 0 }, 6 }, { { 150, 120, 0 }, 0 },
};

PaletteKey palette_las_vegas_26[] = {
    { { 0, 0, 255 }, 20 }, { { 255, 255, 255 }, 0 },
};

PaletteKey palette_las_vegas_27[] = {
    { { 60, 37, 0 }, 10 }, { { 255, 90, 0 }, 18 }, { { 255, 255, 0 }, 10 }, { { 255, 90, 0 }, 18 },
    { { 110, 50, 0 }, 10 },
};

PaletteKey palette_las_vegas_28[] = {
    { { 50, 50, 255 }, 2 }, { { 100, 50, 255 }, 2 }, { { 100, 150, 255 }, 2 }, { { 100, 150, 255 }, 0 },
};

PaletteKey palette_las_vegas_29[] = {
    { { 100, 150, 255 }, 2 }, { { 50, 50, 255 }, 2 }, { { 100, 50, 255 }, 2 }, { { 100, 150, 255 }, 0 },
};

PaletteKey palette_las_vegas_30[] = {
    { { 100, 150, 255 }, 2 }, { { 100, 150, 255 }, 2 }, { { 50, 50, 255 }, 2 }, { { 100, 50, 255 }, 0 },
};

PaletteKey palette_las_vegas_31[] = { WHITE };

PaletteTrack palette_las_vegas[] = {
    { 1, palette_las_vegas_00 }, { 1, palette_las_vegas_01 }, { 1, palette_las_vegas_02 },
    { 1, palette_las_vegas_03 }, { 1, palette_las_vegas_04 }, { 1, palette_las_vegas_05 },
    { 1, palette_las_vegas_06 }, { 1, palette_las_vegas_07 }, { 1, palette_las_vegas_08 },
    { 1, palette_las_vegas_09 }, { 1, palette_las_vegas_10 }, { 1, palette_las_vegas_11 },
    { 1, palette_las_vegas_12 }, { 1, palette_las_vegas_13 }, { 1, palette_las_vegas_14 },
    { 1, palette_las_vegas_15 }, { 1, palette_las_vegas_16 }, { 1, palette_las_vegas_17 },
    { 1, palette_las_vegas_18 }, { 1, palette_las_vegas_19 }, { 1, palette_las_vegas_20 },
    { 1, palette_las_vegas_21 }, { 1, palette_las_vegas_22 }, { 1, palette_las_vegas_23 },
    { 1, palette_las_vegas_24 }, { 1, palette_las_vegas_25 }, { 1, palette_las_vegas_26 },
    { 1, palette_las_vegas_27 }, { 1, palette_las_vegas_28 }, { 1, palette_las_vegas_29 },
    { 1, palette_las_vegas_30 }, { 1, palette_las_vegas_31 }, { 1, palette_common_32 },
    { 1, palette_common_33 }, { 1, palette_common_34 }, { 1, palette_common_35 }, { 1, palette_common_36 },
    { 1, palette_common_37 }, { 1, palette_common_38 }, { 1, palette_common_39 }, { 1, palette_common_40 },
    { 1, palette_common_41 }, { 1, palette_common_42 }, { 1, palette_common_43 }, { 1, palette_common_44 },
    { 1, palette_common_45 }, { 1, palette_common_46 }, { 1, palette_common_47 }, { 1, palette_common_48 },
    { 1, palette_common_49 }, { 1, palette_common_50 }, { 1, palette_common_51 }, { 1, palette_common_52 },
    { 1, palette_common_53 }, { 1, palette_common_54 }, { 1, palette_common_55 }, { 1, palette_common_56 },
    { 1, palette_common_57 }, { 1, palette_common_58 }, { 1, palette_common_59 }, { 1, palette_common_60 },
    { 1, palette_common_61 }, { 1, palette_common_62 }, { 1, palette_common_63 }, { 0, 0 },
};

PaletteKey palette_los_angeles_00[] = {
    { { 255, 150, 15 }, 23 }, { { 255, 150, 15 }, 5 }, { { 64, 32, 0 }, 23 }, { { 64, 32, 0 }, 5 },
    { { 255, 150, 15 }, 0 },
};

PaletteKey palette_los_angeles_01[] = {
    { { 0, 0, 64 }, 6 }, { { 0, 0, 64 }, 1 }, { { 0, 0, 255 }, 1 }, { { 0, 0, 255 }, 1 },
    { { 255, 255, 255 }, 5 }, { { 0, 0, 255 }, 20 }, { { 0, 0, 64 }, 6 }, { { 0, 0, 64 }, 0 },
};

PaletteKey palette_los_angeles_02[] = {
    { { 64, 0, 0 }, 6 }, { { 64, 0, 0 }, 1 }, { { 255, 0, 0 }, 1 }, { { 255, 0, 0 }, 1 },
    { { 255, 255, 255 }, 5 }, { { 255, 0, 0 }, 20 }, { { 64, 0, 0 }, 6 }, { { 64, 0, 0 }, 0 },
};

PaletteKey palette_los_angeles_03[] = {
    { { 0, 0, 64 }, 3 }, { { 0, 0, 64 }, 1 }, { { 0, 0, 255 }, 1 }, { { 0, 0, 255 }, 1 },
    { { 255, 255, 255 }, 5 }, { { 0, 0, 255 }, 20 }, { { 0, 0, 64 }, 9 }, { { 0, 0, 64 }, 0 },
};

PaletteKey palette_los_angeles_04[] = {
    { { 64, 0, 0 }, 9 }, { { 64, 0, 0 }, 1 }, { { 255, 0, 0 }, 1 }, { { 255, 0, 0 }, 1 },
    { { 255, 255, 255 }, 5 }, { { 255, 0, 0 }, 20 }, { { 64, 0, 0 }, 3 }, { { 64, 0, 0 }, 0 },
};

PaletteKey palette_los_angeles_05[] = {
    { { 0, 0, 64 }, 1 }, { { 0, 0, 64 }, 1 }, { { 0, 0, 255 }, 1 }, { { 0, 0, 255 }, 1 },
    { { 255, 255, 255 }, 5 }, { { 0, 0, 255 }, 20 }, { { 0, 0, 64 }, 12 }, { { 0, 0, 64 }, 0 },
};

PaletteKey palette_los_angeles_06[] = {
    { { 64, 0, 0 }, 12 }, { { 64, 0, 0 }, 1 }, { { 255, 0, 0 }, 1 }, { { 255, 0, 0 }, 1 },
    { { 255, 255, 255 }, 5 }, { { 255, 0, 0 }, 20 }, { { 64, 0, 0 }, 1 }, { { 64, 0, 0 }, 0 },
};

PaletteKey palette_los_angeles_07[] = {
    { { 0, 0, 0 }, 10 }, { { 255, 255, 255 }, 6 }, { { 255, 255, 255 }, 30 }, { { 255, 255, 255 }, 6 },
    { { 0, 0, 0 }, 10 }, { { 0, 0, 0 }, 0 },
};

PaletteKey palette_los_angeles_08[] = {
    { { 255, 127, 0 }, 20 }, { { 255, 127, 0 }, 2 }, { { 255, 255, 255 }, 2 }, { { 255, 127, 0 }, 40 },
    { { 255, 127, 0 }, 0 },
};

PaletteKey palette_los_angeles_09[] = {
    { { 255, 255, 255 }, 30 }, { { 255, 255, 255 }, 5 }, { { 64, 64, 64 }, 30 }, { { 64, 64, 64 }, 5 },
    { { 255, 255, 255 }, 0 },
};

PaletteKey palette_los_angeles_10[] = { WHITE };
PaletteKey palette_los_angeles_11[] = { WHITE };
PaletteKey palette_los_angeles_12[] = { WHITE };
PaletteKey palette_los_angeles_13[] = { WHITE };
PaletteKey palette_los_angeles_14[] = { WHITE };
PaletteKey palette_los_angeles_15[] = { WHITE };
PaletteKey palette_los_angeles_16[] = { WHITE };
PaletteKey palette_los_angeles_17[] = { WHITE };
PaletteKey palette_los_angeles_18[] = { WHITE };
PaletteKey palette_los_angeles_19[] = { WHITE };
PaletteKey palette_los_angeles_20[] = { WHITE };
PaletteKey palette_los_angeles_21[] = { WHITE };
PaletteKey palette_los_angeles_22[] = { WHITE };
PaletteKey palette_los_angeles_23[] = { WHITE };
PaletteKey palette_los_angeles_24[] = { WHITE };
PaletteKey palette_los_angeles_25[] = { WHITE };
PaletteKey palette_los_angeles_26[] = { WHITE };
PaletteKey palette_los_angeles_27[] = { WHITE };
PaletteKey palette_los_angeles_28[] = { WHITE };
PaletteKey palette_los_angeles_29[] = { WHITE };
PaletteKey palette_los_angeles_30[] = { WHITE };
PaletteKey palette_los_angeles_31[] = { WHITE };

PaletteTrack palette_los_angeles[] = {
    { 1, palette_los_angeles_00 }, { 1, palette_los_angeles_01 }, { 1, palette_los_angeles_02 },
    { 1, palette_los_angeles_03 }, { 1, palette_los_angeles_04 }, { 1, palette_los_angeles_05 },
    { 1, palette_los_angeles_06 }, { 1, palette_los_angeles_07 }, { 1, palette_los_angeles_08 },
    { 1, palette_los_angeles_09 }, { 1, palette_los_angeles_10 }, { 1, palette_los_angeles_11 },
    { 1, palette_los_angeles_12 }, { 1, palette_los_angeles_13 }, { 1, palette_los_angeles_14 },
    { 1, palette_los_angeles_15 }, { 1, palette_los_angeles_16 }, { 1, palette_los_angeles_17 },
    { 1, palette_los_angeles_18 }, { 1, palette_los_angeles_19 }, { 1, palette_los_angeles_20 },
    { 1, palette_los_angeles_21 }, { 1, palette_los_angeles_22 }, { 1, palette_los_angeles_23 },
    { 1, palette_los_angeles_24 }, { 1, palette_los_angeles_25 }, { 1, palette_los_angeles_26 },
    { 1, palette_los_angeles_27 }, { 1, palette_los_angeles_28 }, { 1, palette_los_angeles_29 },
    { 1, palette_los_angeles_30 }, { 1, palette_los_angeles_31 }, { 1, palette_common_32 },
    { 1, palette_common_33 }, { 1, palette_common_34 }, { 1, palette_common_35 }, { 1, palette_common_36 },
    { 1, palette_common_37 }, { 1, palette_common_38 }, { 1, palette_common_39 }, { 1, palette_common_40 },
    { 1, palette_common_41 }, { 1, palette_common_42 }, { 1, palette_common_43 }, { 1, palette_common_44 },
    { 1, palette_common_45 }, { 1, palette_common_46 }, { 1, palette_common_47 }, { 1, palette_common_48 },
    { 1, palette_common_49 }, { 1, palette_common_50 }, { 1, palette_common_51 }, { 1, palette_common_52 },
    { 1, palette_common_53 }, { 1, palette_common_54 }, { 1, palette_common_55 }, { 1, palette_common_56 },
    { 1, palette_common_57 }, { 1, palette_common_58 }, { 1, palette_common_59 }, { 1, palette_common_60 },
    { 1, palette_common_61 }, { 1, palette_common_62 }, { 1, palette_common_63 }, { 0, 0 },
};

PaletteKey palette_alcatraz_00[] = {
    { { 125, 125, 125 }, 1 }, { { 255, 125, 125 }, 2 }, { { 125, 125, 125 }, 0 },
};

PaletteKey palette_alcatraz_01[] = {
    { { 125, 125, 125 }, 100 }, { { 255, 125, 125 }, 10 }, { { 255, 255, 255 }, 60 },
      { { 125, 125, 125 }, 0 },
};

PaletteKey palette_alcatraz_02[] = {
    { { 255, 255, 255 }, 15 }, { { 125, 125, 125 }, 40 }, { { 255, 125, 125 }, 10 },
      { { 200, 200, 200 }, 10 },
    { { 255, 125, 125 }, 10 }, { { 125, 125, 125 }, 10 }, { { 255, 255, 255 }, 0 },
};

PaletteKey palette_alcatraz_03[] = {
    { { 125, 125, 125 }, 28 }, { { 255, 255, 255 }, 30 }, { { 125, 125, 125 }, 15 },
      { { 100, 100, 100 }, 15 },
    { { 125, 125, 125 }, 0 },
};

PaletteKey palette_alcatraz_04[] = {
    { { 255, 255, 255 }, 1 }, { { 125, 125, 125 }, 2 }, { { 255, 255, 255 }, 15 }, { { 255, 255, 255 }, 2 },
    { { 125, 125, 125 }, 3 }, { { 255, 255, 255 }, 0 },
};

PaletteKey palette_alcatraz_05[] = {
    { { 255, 125, 125 }, 30 }, { { 125, 125, 125 }, 30 }, { { 255, 125, 125 }, 0 },
};

PaletteKey palette_alcatraz_06[] = {
    { { 160, 0, 0 }, 48 }, { { 0, 0, 0 }, 12 }, { { 0, 0, 0 }, 1 }, { { 200, 200, 0 }, 1 },
    { { 255, 255, 255 }, 1 }, { { 0, 0, 0 }, 1 }, { { 255, 0, 0 }, 0 },
};

PaletteKey palette_alcatraz_07[] = { WHITE };
PaletteKey palette_alcatraz_08[] = { WHITE };
PaletteKey palette_alcatraz_09[] = { WHITE };
PaletteKey palette_alcatraz_10[] = { WHITE };
PaletteKey palette_alcatraz_11[] = { WHITE };
PaletteKey palette_alcatraz_12[] = { WHITE };
PaletteKey palette_alcatraz_13[] = { WHITE };
PaletteKey palette_alcatraz_14[] = { WHITE };
PaletteKey palette_alcatraz_15[] = { WHITE };
PaletteKey palette_alcatraz_16[] = { WHITE };
PaletteKey palette_alcatraz_17[] = { WHITE };
PaletteKey palette_alcatraz_18[] = { WHITE };
PaletteKey palette_alcatraz_19[] = { WHITE };
PaletteKey palette_alcatraz_20[] = { WHITE };
PaletteKey palette_alcatraz_21[] = { WHITE };
PaletteKey palette_alcatraz_22[] = { WHITE };
PaletteKey palette_alcatraz_23[] = { WHITE };
PaletteKey palette_alcatraz_24[] = { WHITE };
PaletteKey palette_alcatraz_25[] = { WHITE };
PaletteKey palette_alcatraz_26[] = { WHITE };
PaletteKey palette_alcatraz_27[] = { WHITE };
PaletteKey palette_alcatraz_28[] = { WHITE };
PaletteKey palette_alcatraz_29[] = { WHITE };
PaletteKey palette_alcatraz_30[] = { WHITE };
PaletteKey palette_alcatraz_31[] = { WHITE };

PaletteTrack palette_alcatraz[] = {
    { 1, palette_alcatraz_00 }, { 1, palette_alcatraz_01 }, { 1, palette_alcatraz_02 },
    { 1, palette_alcatraz_03 }, { 1, palette_alcatraz_04 }, { 1, palette_alcatraz_05 },
    { 1, palette_alcatraz_06 }, { 1, palette_alcatraz_07 }, { 1, palette_alcatraz_08 },
    { 1, palette_alcatraz_09 }, { 1, palette_alcatraz_10 }, { 1, palette_alcatraz_11 },
    { 1, palette_alcatraz_12 }, { 1, palette_alcatraz_13 }, { 1, palette_alcatraz_14 },
    { 1, palette_alcatraz_15 }, { 1, palette_alcatraz_16 }, { 1, palette_alcatraz_17 },
    { 1, palette_alcatraz_18 }, { 1, palette_alcatraz_19 }, { 1, palette_alcatraz_20 },
    { 1, palette_alcatraz_21 }, { 1, palette_alcatraz_22 }, { 1, palette_alcatraz_23 },
    { 1, palette_alcatraz_24 }, { 1, palette_alcatraz_25 }, { 1, palette_alcatraz_26 },
    { 1, palette_alcatraz_27 }, { 1, palette_alcatraz_28 }, { 1, palette_alcatraz_29 },
    { 1, palette_alcatraz_30 }, { 1, palette_alcatraz_31 }, { 1, palette_common_32 },
    { 1, palette_common_33 }, { 1, palette_common_34 }, { 1, palette_common_35 }, { 1, palette_common_36 },
    { 1, palette_common_37 }, { 1, palette_common_38 }, { 1, palette_common_39 }, { 1, palette_common_40 },
    { 1, palette_common_41 }, { 1, palette_common_42 }, { 1, palette_common_43 }, { 1, palette_common_44 },
    { 1, palette_common_45 }, { 1, palette_common_46 }, { 1, palette_common_47 }, { 1, palette_common_48 },
    { 1, palette_common_49 }, { 1, palette_common_50 }, { 1, palette_common_51 }, { 1, palette_common_52 },
    { 1, palette_common_53 }, { 1, palette_common_54 }, { 1, palette_common_55 }, { 1, palette_common_56 },
    { 1, palette_common_57 }, { 1, palette_common_58 }, { 1, palette_common_59 }, { 1, palette_common_60 },
    { 1, palette_common_61 }, { 1, palette_common_62 }, { 1, palette_common_63 }, { 0, 0 },
};

PaletteKey palette_yosemite_00[] = {
    { { 255, 255, 255 }, 50 }, { { 128, 128, 128 }, 10 }, { { 255, 255, 255 }, 0 },
};

PaletteKey palette_yosemite_01[] = {
    { { 255, 255, 255 }, 1 }, { { 225, 225, 225 }, 0 },
};

PaletteKey palette_yosemite_02[] = {
    { { 255, 255, 255 }, 5 }, { { 255, 240, 0 }, 35 }, { { 0, 0, 0 }, 0 },
};

PaletteKey palette_yosemite_03[] = {
    { { 255, 255, 255 }, 40 }, { { 128, 150, 255 }, 10 }, { { 255, 255, 255 }, 0 },
};

PaletteKey palette_yosemite_04[] = { WHITE };
PaletteKey palette_yosemite_05[] = { WHITE };
PaletteKey palette_yosemite_06[] = { WHITE };
PaletteKey palette_yosemite_07[] = { WHITE };
PaletteKey palette_yosemite_08[] = { WHITE };
PaletteKey palette_yosemite_09[] = { WHITE };
PaletteKey palette_yosemite_10[] = { WHITE };
PaletteKey palette_yosemite_11[] = { WHITE };
PaletteKey palette_yosemite_12[] = { WHITE };
PaletteKey palette_yosemite_13[] = { WHITE };
PaletteKey palette_yosemite_14[] = { WHITE };

PaletteKey palette_yosemite_15[] = {
    { { 0, 0, 0 }, 10 }, { { 0, 70, 190 }, 30 }, { { 0, 0, 0 }, 5 }, { { 0, 0, 0 }, 10 },
    { { 0, 255, 0 }, 15 }, { { 0, 100, 0 }, 15 }, { { 0, 0, 0 }, 5 }, { { 0, 0, 0 }, 0 },
};

PaletteKey palette_yosemite_16[] = {
    { { 0, 0, 0 }, 10 }, { { 255, 0, 0 }, 15 }, { { 100, 0, 0 }, 15 }, { { 0, 0, 0 }, 5 },
    { { 0, 0, 0 }, 0 },
};

PaletteKey palette_yosemite_17[] = { WHITE };
PaletteKey palette_yosemite_18[] = { WHITE };
PaletteKey palette_yosemite_19[] = { WHITE };
PaletteKey palette_yosemite_20[] = { WHITE };
PaletteKey palette_yosemite_21[] = { WHITE };
PaletteKey palette_yosemite_22[] = { WHITE };
PaletteKey palette_yosemite_23[] = { WHITE };
PaletteKey palette_yosemite_24[] = { WHITE };
PaletteKey palette_yosemite_25[] = { WHITE };
PaletteKey palette_yosemite_26[] = { WHITE };
PaletteKey palette_yosemite_27[] = { WHITE };
PaletteKey palette_yosemite_28[] = { WHITE };
PaletteKey palette_yosemite_29[] = { WHITE };
PaletteKey palette_yosemite_30[] = { WHITE };
PaletteKey palette_yosemite_31[] = { WHITE };

PaletteTrack palette_yosemite[] = {
    { 1, palette_yosemite_00 }, { 1, palette_yosemite_01 }, { 1, palette_yosemite_02 },
    { 1, palette_yosemite_03 }, { 1, palette_yosemite_04 }, { 1, palette_yosemite_05 },
    { 1, palette_yosemite_06 }, { 1, palette_yosemite_07 }, { 1, palette_yosemite_08 },
    { 1, palette_yosemite_09 }, { 1, palette_yosemite_10 }, { 1, palette_yosemite_11 },
    { 1, palette_yosemite_12 }, { 1, palette_yosemite_13 }, { 1, palette_yosemite_14 },
    { 1, palette_yosemite_15 }, { 1, palette_yosemite_16 }, { 1, palette_yosemite_17 },
    { 1, palette_yosemite_18 }, { 1, palette_yosemite_19 }, { 1, palette_yosemite_20 },
    { 1, palette_yosemite_21 }, { 1, palette_yosemite_22 }, { 1, palette_yosemite_23 },
    { 1, palette_yosemite_24 }, { 1, palette_yosemite_25 }, { 1, palette_yosemite_26 },
    { 1, palette_yosemite_27 }, { 1, palette_yosemite_28 }, { 1, palette_yosemite_29 },
    { 1, palette_yosemite_30 }, { 1, palette_yosemite_31 }, { 1, palette_common_32 },
    { 1, palette_common_33 }, { 1, palette_common_34 }, { 1, palette_common_35 }, { 1, palette_common_36 },
    { 1, palette_common_37 }, { 1, palette_common_38 }, { 1, palette_common_39 }, { 1, palette_common_40 },
    { 1, palette_common_41 }, { 1, palette_common_42 }, { 1, palette_common_43 }, { 1, palette_common_44 },
    { 1, palette_common_45 }, { 1, palette_common_46 }, { 1, palette_common_47 }, { 1, palette_common_48 },
    { 1, palette_common_49 }, { 1, palette_common_50 }, { 1, palette_common_51 }, { 1, palette_common_52 },
    { 1, palette_common_53 }, { 1, palette_common_54 }, { 1, palette_common_55 }, { 1, palette_common_56 },
    { 1, palette_common_57 }, { 1, palette_common_58 }, { 1, palette_common_59 }, { 1, palette_common_60 },
    { 1, palette_common_61 }, { 1, palette_common_62 }, { 1, palette_common_63 }, { 0, 0 },
};

PaletteKey palette_valley_of_fire_00[] = {
    { { 0, 0, 0 }, 4 }, { { 255, 255, 255 }, 1 }, { { 0, 255, 0 }, 30 }, { { 0, 0, 0 }, 0 },
};

PaletteKey palette_valley_of_fire_01[] = {
    { { 255, 255, 255 }, 4 }, { { 255, 210, 50 }, 16 }, { { 140, 130, 40 }, 12 }, { { 50, 50, 50 }, 4 },
    { { 255, 255, 255 }, 0 },
};

PaletteKey palette_valley_of_fire_02[] = {
    { { 255, 255, 255 }, 10 }, { { 255, 230, 120 }, 12 }, { { 255, 140, 0 }, 14 }, { { 255, 255, 255 }, 0 },
};

PaletteKey palette_valley_of_fire_03[] = {
    { { 255, 255, 255 }, 1 }, { { 255, 255, 150 }, 1 }, { { 220, 220, 0 }, 1 }, { { 255, 255, 255 }, 0 },
};

PaletteKey palette_valley_of_fire_04[] = {
    { { 255, 255, 255 }, 1 }, { { 255, 230, 200 }, 2 }, { { 255, 255, 255 }, 0 },
};

PaletteKey palette_valley_of_fire_05[] = {
    { { 100, 170, 140 }, 10 }, { { 255, 255, 255 }, 14 }, { { 200, 255, 200 }, 16 }, { { 100, 170, 140 }, 0 },
};

PaletteKey palette_valley_of_fire_06[] = {
    { { 0, 200, 40 }, 1 }, { { 0, 255, 80 }, 1 }, { { 0, 200, 40 }, 0 },
};

PaletteKey palette_valley_of_fire_07[] = {
    { { 0, 0, 0 }, 1 }, { { 255, 255, 255 }, 2 }, { { 255, 150, 0 }, 4 }, { { 255, 0, 0 }, 26 },
    { { 0, 0, 0 }, 0 },
};

PaletteKey palette_valley_of_fire_08[] = {
    { { 255, 255, 255 }, 10 }, { { 255, 255, 0 }, 12 }, { { 255, 80, 0 }, 14 }, { { 255, 255, 255 }, 0 },
};

PaletteKey palette_valley_of_fire_09[] = { WHITE };
PaletteKey palette_valley_of_fire_10[] = { WHITE };
PaletteKey palette_valley_of_fire_11[] = { WHITE };
PaletteKey palette_valley_of_fire_12[] = { WHITE };
PaletteKey palette_valley_of_fire_13[] = { WHITE };
PaletteKey palette_valley_of_fire_14[] = { WHITE };
PaletteKey palette_valley_of_fire_15[] = { WHITE };
PaletteKey palette_valley_of_fire_16[] = { WHITE };
PaletteKey palette_valley_of_fire_17[] = { WHITE };
PaletteKey palette_valley_of_fire_18[] = { WHITE };
PaletteKey palette_valley_of_fire_19[] = { WHITE };
PaletteKey palette_valley_of_fire_20[] = { WHITE };
PaletteKey palette_valley_of_fire_21[] = { WHITE };
PaletteKey palette_valley_of_fire_22[] = { WHITE };
PaletteKey palette_valley_of_fire_23[] = { WHITE };
PaletteKey palette_valley_of_fire_24[] = { WHITE };
PaletteKey palette_valley_of_fire_25[] = { WHITE };
PaletteKey palette_valley_of_fire_26[] = { WHITE };
PaletteKey palette_valley_of_fire_27[] = { WHITE };
PaletteKey palette_valley_of_fire_28[] = { WHITE };
PaletteKey palette_valley_of_fire_29[] = { WHITE };
PaletteKey palette_valley_of_fire_30[] = { WHITE };
PaletteKey palette_valley_of_fire_31[] = { WHITE };

PaletteTrack palette_valley_of_fire[] = {
    { 1, palette_valley_of_fire_00 }, { 1, palette_valley_of_fire_01 }, { 1, palette_valley_of_fire_02 },
    { 1, palette_valley_of_fire_03 }, { 1, palette_valley_of_fire_04 }, { 1, palette_valley_of_fire_05 },
    { 1, palette_valley_of_fire_06 }, { 1, palette_valley_of_fire_07 }, { 1, palette_valley_of_fire_08 },
    { 1, palette_valley_of_fire_09 }, { 1, palette_valley_of_fire_10 }, { 1, palette_valley_of_fire_11 },
    { 1, palette_valley_of_fire_12 }, { 1, palette_valley_of_fire_13 }, { 1, palette_valley_of_fire_14 },
    { 1, palette_valley_of_fire_15 }, { 1, palette_valley_of_fire_16 }, { 1, palette_valley_of_fire_17 },
    { 1, palette_valley_of_fire_18 }, { 1, palette_valley_of_fire_19 }, { 1, palette_valley_of_fire_20 },
    { 1, palette_valley_of_fire_21 }, { 1, palette_valley_of_fire_22 }, { 1, palette_valley_of_fire_23 },
    { 1, palette_valley_of_fire_24 }, { 1, palette_valley_of_fire_25 }, { 1, palette_valley_of_fire_26 },
    { 1, palette_valley_of_fire_27 }, { 1, palette_valley_of_fire_28 }, { 1, palette_valley_of_fire_29 },
    { 1, palette_valley_of_fire_30 }, { 1, palette_valley_of_fire_31 }, { 1, palette_common_32 },
    { 1, palette_common_33 }, { 1, palette_common_34 }, { 1, palette_common_35 }, { 1, palette_common_36 },
    { 1, palette_common_37 }, { 1, palette_common_38 }, { 1, palette_common_39 }, { 1, palette_common_40 },
    { 1, palette_common_41 }, { 1, palette_common_42 }, { 1, palette_common_43 }, { 1, palette_common_44 },
    { 1, palette_common_45 }, { 1, palette_common_46 }, { 1, palette_common_47 }, { 1, palette_common_48 },
    { 1, palette_common_49 }, { 1, palette_common_50 }, { 1, palette_common_51 }, { 1, palette_common_52 },
    { 1, palette_common_53 }, { 1, palette_common_54 }, { 1, palette_common_55 }, { 1, palette_common_56 },
    { 1, palette_common_57 }, { 1, palette_common_58 }, { 1, palette_common_59 }, { 1, palette_common_60 },
    { 1, palette_common_61 }, { 1, palette_common_62 }, { 1, palette_common_63 }, { 0, 0 },
};

PaletteTrack *palette_animations[] = {
    palette_los_angeles, palette_las_vegas, palette_alcatraz, palette_yosemite, palette_valley_of_fire,
};

void palette_animation_init(u32 stage)
{
    u32 track;
    s32 total, key;

    switch (stage) {
    case STAGE_LAS_VEGAS:
        stage = SET_LAS_VEGAS;
        break;
    case STAGE_VALLEY_OF_FIRE:
        stage = SET_VALLEY_OF_FIRE;
        break;
    case STAGE_ALCATRAZ:
        stage = SET_ALCATRAZ;
        break;
    case STAGE_YOSEMITE:
        stage = SET_YOSEMITE;
        break;
    case 0:
    case STAGE_LOS_ANGELES:
    default:
        stage = SET_LOS_ANGELES;
        break;
    }
    if (stage > SET_VALLEY_OF_FIRE)
        palette_tracks = palette_animations[SET_LOS_ANGELES];
    else
        palette_tracks = palette_animations[stage];
    for (palette_track_count = 0; palette_tracks[palette_track_count].total; palette_track_count++)
        ;
    for (track = 0; track < palette_track_count; track++) {
        palette_times[track] = 0;
        total = 0;
        for (key = 0; palette_tracks[track].keys[key].length; key++)
            total += palette_tracks[track].keys[key].length;
        palette_tracks[track].total = total;
    }
}

void palette_animation_run(void)
{
    u32 track;
    s32 key, channel, end, start;
    f32 from, to, rate;
    u16 color[3];

    for (track = 0; track < palette_track_count; track++) {
        key = 0;
        for (end = 0; palette_times[track] >= end; key++) {
            if (palette_tracks[track].total <= end)
                break;
            end += palette_tracks[track].keys[key].length;
        }
        if (palette_tracks[track].total != palette_times[track])
            key--;
        if (palette_tracks[track].keys[key].length != 0 &&
            palette_times[track] < palette_tracks[track].total) {
            for (channel = 0; channel < 3; channel++) {
                to = palette_tracks[track].keys[key + 1].color[channel];
                from = palette_tracks[track].keys[key].color[channel];
                rate = (to - from) / palette_tracks[track].keys[key].length;
                start = end - palette_tracks[track].keys[key].length;
                color[channel] = rate * (palette_times[track] - start) + from;
            }
        } else {
            for (channel = 0; channel < 3; channel++)
                color[channel] = palette_tracks[track].keys[key].color[channel];
        }
        palette_colors[track] = color[0] << 16 | color[1] << 8 | color[2];
        if (++palette_times[track] > palette_tracks[track].total)
            palette_times[track] = 0;
    }
    color_table_send(palette_colors, palette_track_count);
    if (debug_page == PAGE_PALETTE_EDIT)
        palette_edit();
}

void palette_edit(void)
{
    u16 i;
    u16 key;
    u16 key_count;
    u16 total;
    s32 step = 1;

    if ((pads[1].held & EDIT_LESS) || (pads[1].held & EDIT_MORE)) {
        palette_edit_hold++;
        if (palette_edit_hold > REPEAT_TIME)
            palette_edit_hold = REPEAT_TIME;
    } else {
        palette_edit_hold = 0;
    }
    for (palette_track_count = 0; palette_tracks[palette_track_count].total; palette_track_count++)
        ;
    if (palette_edit_track >= palette_track_count)
        palette_edit_track = palette_track_count - 1;
    for (key_count = 0; palette_tracks[palette_edit_track].keys[key_count].length; key_count++)
        ;

    if (pads[1].pressed & PAD_UP) {
        if (palette_edit_row)
            palette_edit_row--;
    }
    if (pads[1].pressed & PAD_DOWN) {
        if (palette_edit_row < key_count + 2)
            palette_edit_row++;
    }
    if (palette_edit_row > key_count + 1)
        palette_edit_row = key_count + 1;
    if (pads[1].pressed & PAD_LEFT) {
        if (palette_edit_column)
            palette_edit_column--;
    }
    if (pads[1].pressed & PAD_RIGHT) {
        if (palette_edit_column < COLUMN_LENGTH)
            palette_edit_column++;
    }
    if (palette_edit_column > COLUMN_LENGTH)
        palette_edit_column = COLUMN_LENGTH;
    if (palette_edit_row == 0) {
        if (palette_edit_column > COLUMN_TRACK)
            palette_edit_column = COLUMN_TRACK;
    }

    for (i = 10; i < 40; i++) {
        text_locate(35, i);
        text_printf("                                ");
    }

    if (palette_edit_row == 0) {
        if (palette_edit_column > 2)
            palette_edit_column = COLUMN_TRACK;
        if (palette_edit_column == COLUMN_RESET) {
            text_locate(35, 10);
            text_printf("->");
            text_locate(49, 11);
            text_printf("^^^^^");
        } else {
            text_locate(35, 10);
            text_printf("->");
            text_locate(57, 11);
            text_printf("^^^");
        }
    } else {
        text_locate(35, palette_edit_row * 2 + 10);
        text_printf("->");
        if (palette_edit_column < COLUMN_LENGTH) {
            text_locate(palette_edit_column * 4 + 38, palette_edit_row * 2 + 11);
            text_printf("^^^");
        } else {
            text_locate((palette_edit_column - COLUMN_LENGTH) * 5 + 51, palette_edit_row * 2 + 11);
            text_printf("^^^");
        }
    }

    if (pads[1].held & EDIT_FAST)
        step = 5;
    if ((pads[1].pressed & EDIT_LESS) || ((pads[1].held & EDIT_LESS) && palette_edit_hold > 8)) {
        if (palette_edit_row == 0) {
            switch (palette_edit_column) {
            case COLUMN_RESET:
                for (i = 0; i < palette_track_count; i++)
                    palette_times[i] = 0;
                break;
            case COLUMN_TRACK:
                if (palette_edit_track)
                    palette_edit_track--;
                break;
            }
        } else {
            switch (palette_edit_column) {
            case COLUMN_RED:
            case COLUMN_GREEN:
            case COLUMN_BLUE:
                if (EDITED_KEY.color[palette_edit_column] - step <= 256)
                    EDITED_KEY.color[palette_edit_column] -= step;
                else if (EDITED_KEY.color[palette_edit_column] > 0)
                    EDITED_KEY.color[palette_edit_column] = 0;
                break;
            case COLUMN_LENGTH:
                if (palette_edit_row != 1) {
                    if (EDITED_KEY.length - step <= LENGTH_MAX)
                        EDITED_KEY.length -= step;
                    else if (EDITED_KEY.length - step > 0)
                        EDITED_KEY.length = 0;
                } else {
                    if (EDITED_KEY.length - step > 0 && EDITED_KEY.length - step <= LENGTH_MAX)
                        EDITED_KEY.length -= step;
                    else if (EDITED_KEY.length - step > 1)
                        EDITED_KEY.length = 1;
                }
                break;
            }
        }
    }

    if ((pads[1].pressed & EDIT_MORE) || ((pads[1].held & EDIT_MORE) && palette_edit_hold > 8)) {
        if (palette_edit_row == 0) {
            switch (palette_edit_column) {
            case COLUMN_RESET:
                for (i = 0; i < palette_track_count; i++)
                    palette_times[i] = 0;
                break;
            case COLUMN_TRACK:
                if (palette_edit_track < palette_track_count - 1)
                    palette_edit_track++;
                break;
            }
        } else {
            switch (palette_edit_column) {
            case COLUMN_RED:
            case COLUMN_GREEN:
            case COLUMN_BLUE:
                if (EDITED_KEY.color[palette_edit_column] + step <= COLOR_MAX)
                    EDITED_KEY.color[palette_edit_column] += step;
                else if (EDITED_KEY.color[palette_edit_column] < COLOR_MAX)
                    EDITED_KEY.color[palette_edit_column] = COLOR_MAX;
                break;
            case COLUMN_LENGTH:
                if (EDITED_KEY.length + step <= LENGTH_MAX)
                    EDITED_KEY.length += step;
                else if (EDITED_KEY.length < LENGTH_MAX)
                    EDITED_KEY.length = LENGTH_MAX;
                break;
            }
        }
    }

    text_locate(37, 10);
    text_printf("[PAL EDIT]");
    text_locate(48, 10);
    text_printf("[RESET]");
    text_locate(56, 10);
    text_printf("[%3d]", palette_edit_track);
    for (i = 0; i <= key_count; i++) {
        text_locate(37, i * 2 + 12);
        text_printf("[%03d:%03d:%03d][%3d]", palette_tracks[palette_edit_track].keys[i].color[0],
                    palette_tracks[palette_edit_track].keys[i].color[1],
                    palette_tracks[palette_edit_track].keys[i].color[2],
                    palette_tracks[palette_edit_track].keys[i].length);
    }

    for (i = 0; i < palette_track_count; i++) {
        total = 0;
        for (key = 0; palette_tracks[i].keys[key].length; key++)
            total += palette_tracks[i].keys[key].length;
        palette_tracks[i].total = total;
    }
}
