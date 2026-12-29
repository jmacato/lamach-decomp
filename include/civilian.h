#ifndef CIVILIAN_H
#define CIVILIAN_H

#include "types.h"
#include "enemy.h"

extern Enemy *civilian_list;

extern void civilian_list_init(void);
extern Enemy *civilian_find(s32 id);
extern s32 civilian_count();
extern void civilian_count_update(void);
extern void civilian_kill_all(void);
extern s32 civilian_create_id(f32 x, f32 y, f32 z, s32 angle_x, s32 angle_y, s32 angle_z, Vehicle *parent, s32 type);
#endif
