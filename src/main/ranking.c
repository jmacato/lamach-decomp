#include "translate.h"
#include "result.h"
#include "image.h"
#include "tiles.h"
#include "rom/scroll.h"
#include "vector.h"

/* the ranking screen; the first members are images */
typedef struct {
    u16 digits;
    u16 letters;
    u16 title;
    u16 places;
    u16 team_places;
    u16 headings[3];
    s16 table;
    s16 time;
    s16 count;
} Ranking;

extern Ranking ranking_screen;

/* tables, in the order of the screen */
enum {
    TABLE_PLAYERS_1_TO_5,
    TABLE_PLAYERS_6_TO_10,
    TABLE_TEAMS_1_TO_5,
    TABLE_TEAMS_6_TO_10,
    TABLE_LOS_ANGELES,
    TABLE_ALCATRAZ,
    TABLE_LAS_VEGAS,
    TABLE_YOSEMITE,
    TABLE_VALLEY_OF_FIRE,
    TABLE_LAST = TABLE_VALLEY_OF_FIRE
};

enum {
    HEADING_PLAYERS,
    HEADING_TEAMS,
    HEADING_LOS_ANGELES,
    HEADING_LAS_VEGAS,
    HEADING_ALCATRAZ,
    HEADING_YOSEMITE,
    HEADING_VALLEY_OF_FIRE
};

enum { PLACE_OF_PLAYER, PLACE_OF_TEAM };
enum { DIGIT_POINTS = 10, DIGIT_COMMA = 11 };
enum { LETTER_0 = 26, LETTER_DOT = 36, LETTER_COLON = 37 };

/* times of one table */
enum { SLIDE_IN = 30, SLIDE_IN_END = 50, SLIDE_OUT = 360, TABLE_END = 400 };

#define ROWS 5
#define SCORE_MAX 99999999

#define DRAW_SPRITE(x, y, sprite, image) \
    ranking_draw_sprite(x, y, (sprite).left, (sprite).top, (sprite).width, (sprite).height, image)

#define DRAW_HEADING_LINE(y, line, image) \
    image_draw_part(BACK_COLUMN, y, (line).left, (line).top, (line).width, (line).height, image)

#define DRAW_HEADING(first, image) \
    DRAW_HEADING_LINE(0, headings[first], image); \
    DRAW_HEADING_LINE(43, headings[first + 1], image)

#define DRAW_PLAYER(ranks, place) \
    ranking_draw_player(x + 2, row * 5 + 11, row + place, \
        ranks[row + place - 1].name, ranks[row + place - 1].score)

#define DRAW_TEAM(ranks, place) \
    ranking_draw_team(x, row * 5 + 11, row + place, \
        ranks[row + place - 1].name[0], ranks[row + place - 1].name[1], ranks[row + place - 1].score)

void ranking_draw_sprite(s32 x, s32 y, s32 left, s32 top, s32 width, s32 height, u16 image)
{
    s32 i;

    for (i = 0; i < width; i++)
        image_draw_part(x + i, y, left + i, top, 1, height, image);
}

void ranking_draw_letter(u16 x, u16 y, u8 letter)
{
    Sprite letters[38] = {
        { 0, 0, 4, 3 },
        { 4, 0, 4, 3 },
        { 8, 0, 4, 3 },
        { 12, 0, 4, 3 },
        { 16, 0, 4, 3 },
        { 20, 0, 4, 3 },
        { 24, 0, 4, 3 },
        { 28, 0, 4, 3 },
        { 32, 0, 4, 3 },
        { 36, 0, 4, 3 },
        { 40, 0, 4, 3 },
        { 44, 0, 4, 3 },
        { 48, 0, 4, 3 },
        { 0, 3, 4, 3 },
        { 4, 3, 4, 3 },
        { 8, 3, 4, 3 },
        { 12, 3, 4, 3 },
        { 16, 3, 4, 3 },
        { 20, 3, 4, 3 },
        { 24, 3, 4, 3 },
        { 28, 3, 4, 3 },
        { 32, 3, 4, 3 },
        { 36, 3, 4, 3 },
        { 40, 3, 4, 3 },
        { 44, 3, 4, 3 },
        { 48, 3, 4, 3 },
        { 0, 6, 4, 3 },
        { 4, 6, 4, 3 },
        { 8, 6, 4, 3 },
        { 12, 6, 4, 3 },
        { 16, 6, 4, 3 },
        { 20, 6, 4, 3 },
        { 24, 6, 4, 3 },
        { 28, 6, 4, 3 },
        { 32, 6, 4, 3 },
        { 36, 6, 4, 3 },
        { 41, 6, 2, 3 },
        { 44, 6, 1, 3 },
    };
    u16 number;

    if (letter >= '0' && letter <= '9') {
        number = letter - '0' + LETTER_0;
        DRAW_SPRITE(x, y, letters[number], ranking_screen.letters);
    }
    if (letter >= 'A' && letter <= 'Z') {
        number = letter - 'A';
        DRAW_SPRITE(x, y, letters[number], ranking_screen.letters);
    }
    if (letter == '.')
        DRAW_SPRITE(x, y, letters[LETTER_DOT], ranking_screen.letters);
    if (letter == ':')
        DRAW_SPRITE(x, y, letters[LETTER_COLON], ranking_screen.letters);
}

void ranking_draw_digit(u16 x, u16 y, s32 digit)
{
    Sprite digits[12] = {
        { 0, 0, 3, 3 },
        { 3, 0, 3, 3 },
        { 6, 0, 3, 3 },
        { 9, 0, 3, 3 },
        { 12, 0, 3, 3 },
        { 15, 0, 3, 3 },
        { 18, 0, 3, 3 },
        { 21, 0, 3, 3 },
        { 24, 0, 3, 3 },
        { 27, 0, 3, 3 },
        { 30, 0, 6, 3 },
        { 36, 0, 1, 3 },
    };

    digit = MIN(digit, DIGIT_COMMA);
    DRAW_SPRITE(x, y, digits[digit], ranking_screen.digits);
}

void ranking_draw_place(u16 x, u16 y, u32 place, s32 kind)
{
    Sprite places[20] = {
        { 0, 0, 8, 3 },
        { 0, 3, 8, 3 },
        { 0, 6, 8, 3 },
        { 0, 9, 8, 3 },
        { 0, 12, 8, 3 },
        { 8, 0, 8, 3 },
        { 8, 3, 8, 3 },
        { 8, 6, 8, 3 },
        { 8, 9, 8, 3 },
        { 8, 12, 8, 3 },
        { 16, 0, 8, 3 },
        { 16, 3, 8, 3 },
        { 16, 6, 8, 3 },
        { 16, 9, 8, 3 },
        { 16, 12, 8, 3 },
        { 24, 0, 8, 3 },
        { 24, 3, 8, 3 },
        { 24, 6, 8, 3 },
        { 24, 9, 8, 3 },
        { 24, 12, 8, 3 },
    };
    Sprite team_places[20] = {
        { 0, 0, 9, 2 },
        { 0, 2, 9, 2 },
        { 0, 4, 9, 2 },
        { 0, 6, 9, 2 },
        { 0, 8, 9, 2 },
        { 9, 0, 9, 2 },
        { 9, 2, 9, 2 },
        { 9, 4, 9, 2 },
        { 9, 6, 9, 2 },
        { 9, 8, 9, 2 },
        { 18, 0, 9, 2 },
        { 18, 2, 9, 2 },
        { 18, 4, 9, 2 },
        { 18, 6, 9, 2 },
        { 18, 8, 9, 2 },
        { 27, 0, 9, 2 },
        { 27, 2, 9, 2 },
        { 27, 4, 9, 2 },
        { 27, 6, 9, 2 },
        { 27, 8, 9, 2 },
    };

    if (place == 0)
        place = 0;
    else
        place--;
    place = MIN(place, 19);
    switch (kind) {
    case PLACE_OF_PLAYER:
        DRAW_SPRITE(x, y, places[place], ranking_screen.places);
        break;
    case PLACE_OF_TEAM:
        DRAW_SPRITE(x, y, team_places[place], ranking_screen.team_places);
        break;
    }
}

void ranking_draw_name(u16 x, u16 y, const char *name)
{
    s32 i;

    for (i = 0; i < 3; i++)
        ranking_draw_letter(x + i * 4, y, name[i]);
}

void ranking_draw_heading(s32 heading)
{
    Sprite headings[8] = {
        { 0, 0, 62, 5 },
        { 0, 5, 62, 5 },
        { 0, 10, 62, 5 },
        { 0, 15, 62, 5 },
        { 0, 20, 62, 5 },
        { 0, 25, 62, 5 },
        { 0, 30, 62, 5 },
        { 0, 35, 62, 5 },
    };

    image_draw(21, 7, ranking_screen.title);
    switch (heading) {
    case HEADING_PLAYERS:
        DRAW_HEADING(0, ranking_screen.headings[0]);
        break;
    case HEADING_TEAMS:
        DRAW_HEADING(2, ranking_screen.headings[0]);
        break;
    case HEADING_LOS_ANGELES:
        DRAW_HEADING(0, ranking_screen.headings[1]);
        break;
    case HEADING_LAS_VEGAS:
        DRAW_HEADING(2, ranking_screen.headings[1]);
        break;
    case HEADING_ALCATRAZ:
        DRAW_HEADING(4, ranking_screen.headings[1]);
        break;
    case HEADING_YOSEMITE:
        DRAW_HEADING(6, ranking_screen.headings[1]);
        break;
    case HEADING_VALLEY_OF_FIRE:
        DRAW_HEADING(0, ranking_screen.headings[2]);
        break;
    }
}

void ranking_draw_score(u16 x, u16 y, u32 score)
{
    s32 i, j;
    s32 gap = 0;
    s32 shown = 0;

    if (score > SCORE_MAX)
        score = SCORE_MAX;
    for (i = 0; i < 8; i++) {
        s32 power = 1;
        s32 digit;

        for (j = 0; j < 7 - i; j++)
            power *= 10;
        digit = score / power;
        digit %= 10;
        if (digit)
            shown++;
        if (shown) {
            ranking_draw_digit(x + i * 3 + gap, y, digit);
            if (i == 1 || i == 4)
                ranking_draw_digit(x + i * 3 + 3 + gap, y, DIGIT_COMMA);
        }
        if (i == 1 || i == 4)
            gap++;
    }
    ranking_draw_digit(x + 27, y, DIGIT_POINTS);
}

void ranking_draw_player(u16 x, u16 y, s32 place, const char *name, s32 score)
{
    ranking_draw_place(x + 2, y, place, PLACE_OF_PLAYER);
    ranking_draw_name(x + 11, y, name);
    ranking_draw_score(x + 26, y, score);
}

void ranking_draw_team(u16 x, u16 y, s32 place, const char *name, const char *partner, s32 score)
{
    ranking_draw_place(x, y - 2, place, PLACE_OF_TEAM);
    ranking_draw_name(x + 2, y, name);
    ranking_draw_letter(x + 14, y - 1, '.');
    ranking_draw_name(x + 16, y, partner);
    ranking_draw_score(x + 29, y, score);
}

void ranking_init(void)
{
    plane_set_mode(LAYER_FRONT, 0, 1, -1);
    plane_set_mode(LAYER_BACK, 0, 1, -1);
    ranking_screen.digits = image_load(picture_digits_ranking);
    ranking_screen.letters = image_load(picture_font_ranking);
    ranking_screen.title = image_load(picture_title_small);
    ranking_screen.places = image_load(picture_ranking_places);
    ranking_screen.team_places = image_load(picture_ranking_team_places);
    ranking_screen.headings[0] = image_load(picture_ranking_headings_best);
    ranking_screen.headings[1] = image_load(picture_ranking_headings_stages);
    ranking_screen.headings[2] = image_load(IMAGE_FILE(ranking_valley_of_fire_heading));
    ranking_screen.count = 0;
    ranking_screen.table = 0;
    ranking_screen.time = 0;
}

void ranking_draw_row(s32 table, s32 row, s32 x)
{
    switch (table) {
    case TABLE_PLAYERS_1_TO_5:
        DRAW_PLAYER(rank_game, 1);
        break;
    case TABLE_PLAYERS_6_TO_10:
        DRAW_PLAYER(rank_game, 6);
        break;
    case TABLE_TEAMS_1_TO_5:
        DRAW_TEAM(rank_game_team, 1);
        break;
    case TABLE_TEAMS_6_TO_10:
        DRAW_TEAM(rank_game_team, 6);
        break;
    case TABLE_LOS_ANGELES:
        DRAW_PLAYER(rank_stage[STAGE_LOS_ANGELES], 1);
        break;
    case TABLE_ALCATRAZ:
        DRAW_PLAYER(rank_stage[STAGE_ALCATRAZ], 1);
        break;
    case TABLE_LAS_VEGAS:
        DRAW_PLAYER(rank_stage[STAGE_LAS_VEGAS], 1);
        break;
    case TABLE_YOSEMITE:
        DRAW_PLAYER(rank_stage[STAGE_YOSEMITE], 1);
        break;
    case TABLE_VALLEY_OF_FIRE:
        DRAW_PLAYER(rank_stage[STAGE_VALLEY_OF_FIRE], 1);
        break;
    }
}

void ranking_run(s32 unused)
{
    s32 i;
    s32 offset;
    s32 x = 0;
    s32 fade = 0;

    if (ranking_screen.time >= 0 && ranking_screen.time < SLIDE_IN)
        fade = 180 - ranking_screen.time * 6;
    if (ranking_screen.time >= SLIDE_IN && ranking_screen.time <= SLIDE_IN_END) {
        for (i = 0; i < ROWS; i++) {
            offset = (ranking_screen.time - SLIDE_IN) * (ranking_screen.time - SLIDE_IN) / 7;
            offset = MIN(offset, 64);
            if (i & 1)
                x = 128 - offset;
            else
                x = offset - 64;
            ranking_draw_row(ranking_screen.table, i, x);
        }
    }
    if (ranking_screen.time > SLIDE_IN_END && ranking_screen.time < SLIDE_OUT) {
        for (i = 0; i < ROWS; i++) {
            ranking_draw_row(ranking_screen.table, i, x);
        }
    }
    if (ranking_screen.time >= SLIDE_OUT) {
        for (i = 0; i < ROWS; i++) {
            offset = (ranking_screen.time - SLIDE_OUT) * (ranking_screen.time - SLIDE_OUT) / 7;
            offset = MIN(offset, 64);
            if (i & 1)
                x = -offset;
            else
                x = offset + 64;
            ranking_draw_row(ranking_screen.table, i, x);
        }
    }
    plane_pair_set_color(4, fade, fade, fade);
    switch (ranking_screen.table) {
    case TABLE_PLAYERS_1_TO_5:
        ranking_draw_heading(HEADING_PLAYERS);
        break;
    case TABLE_PLAYERS_6_TO_10:
        ranking_draw_heading(HEADING_PLAYERS);
        break;
    case TABLE_TEAMS_1_TO_5:
        ranking_draw_heading(HEADING_TEAMS);
        break;
    case TABLE_TEAMS_6_TO_10:
        ranking_draw_heading(HEADING_TEAMS);
        break;
    case TABLE_LOS_ANGELES:
        ranking_draw_heading(HEADING_LOS_ANGELES);
        break;
    case TABLE_ALCATRAZ:
        ranking_draw_heading(HEADING_ALCATRAZ);
        break;
    case TABLE_LAS_VEGAS:
        ranking_draw_heading(HEADING_LAS_VEGAS);
        break;
    case TABLE_YOSEMITE:
        ranking_draw_heading(HEADING_YOSEMITE);
        break;
    case TABLE_VALLEY_OF_FIRE:
        ranking_draw_heading(HEADING_VALLEY_OF_FIRE);
        break;
    }
    if (!(game_flags & GAME_STOP_EFFECTS)) {
        ranking_screen.count++;
        ranking_screen.time++;
        if (ranking_screen.time > TABLE_END) {
            ranking_screen.table++;
            if (ranking_screen.table > TABLE_LAST)
                ranking_screen.table = TABLE_LAST;
            else
                ranking_screen.time = 0;
        }
    }
}
