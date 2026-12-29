#ifndef GROUP_H
#define GROUP_H
/* Tables that place the enemies of a group. */

#include "types.h"

typedef struct {
    Vec position;
    Vec normal;
    Angles rotation;
    s32 type;
    s32 group;
} GroupEntry;

typedef struct {
    GroupEntry *entries;
    s32 types[8];
} GroupTable;
#endif
