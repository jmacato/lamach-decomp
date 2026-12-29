#ifndef ZONE_H
#define ZONE_H

#include "types.h"

typedef struct {
    Vec low, high;
    s32 model;
} Zone;

#endif
