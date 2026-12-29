#ifndef RESULT_H
#define RESULT_H

#include "game.h"
#include "player.h"

/* A part of a picture, in tiles. */
typedef struct { u16 left, top, width, height; } Sprite;

#define TIME_LIMIT_NONE (9999 * 60)

/* Pictures in front of the play screen. A picture of a lower level is not drawn. */
enum { FRONT_WARNING = 0x100, FRONT_CONTINUE = 0x1000, FRONT_RESULT = 0x10000 };
#define FRONT_FROM(level) (~((level) - 1))

/* Pictures that cover the score popup. */
enum { COVER_STAGE_TITLE = 0x10, COVER_NOISE = 0x100 };
#define COVER_ANY ~15

enum { GUNNER_1 = 1, GUNNER_2, BOTH_GUNNERS };

#define RANK_NONE 9999

/* The table of the whole game, for rank_find_place. */
#define TOTAL_RANK -1

/* The result of one player at the end of a stage. */
typedef struct {
    s32 unused[6];
    s32 total;
    s32 completed;
    s32 seconds;
    s32 max_chain;
    s32 damages;
    s32 casualties;
    s32 points;
    s32 score;
    s32 rank;
} StageResult;

/* The result of one player at the end of the game. The ranks are in the order of the page. */
typedef struct {
    s32 los_angeles;
    s32 las_vegas;
    s32 yosemite;
    s32 total;
    s32 alcatraz;
    s32 valley_of_fire;
    s32 ranks[5];
} FinalResult;

/* The rankings have a table for each stage and one for the whole game. */
#define RANK_TABLES 7
#define RANKS 10

typedef struct { char name[4]; s32 score; s32 date; } Rank;
typedef struct { char name[2][4]; s32 score; s32 date; } TeamRank;

extern const u16 ranking_valley_of_fire_heading[];
extern TeamRank rank_game_team[RANKS];
extern Rank rank_game[RANKS];
extern Rank rank_stage[RANK_TABLES][RANKS];
extern TeamRank rank_stage_team[RANK_TABLES][RANKS];

extern void ranking_init(void);
extern void ranking_run(s32 unused);

extern void rank_lists_load(void);
extern s32 name_entry_is_empty(void);
extern void name_entry_reset(void);
#endif
