#ifndef VIEW_H
#define VIEW_H

#include "types.h"

extern s32 view_has_point(const Vec *point, f32 cosine);
extern s32 view_has_point_or_near(const Vec *point, f32 cosine, f32 near);
#endif
