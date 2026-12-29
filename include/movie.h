#ifndef MOVIE_H
#define MOVIE_H

/* The numbers for movie_start. */
enum {
    MOVIE_LA_START, MOVIE_LA_MIDDLE, MOVIE_LA_BOSS, MOVIE_VEGAS_START, MOVIE_ALCATRAZ_START,
    MOVIE_ALCATRAZ_MIDDLE, MOVIE_YOSEMITE_START, MOVIE_VALLEY_START, MOVIE_ENDING, MOVIE_OPENING
};

extern s32 movie_flag_mesh_load();
extern void movie_start();
extern void movie_ending_run(void);
#endif
