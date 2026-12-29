#ifndef VIEWER_H
#define VIEWER_H

#include "types.h"

extern s32 polygon_viewer_models[];
extern u32 viewer_model_count;
extern s32 *anim_viewer_frames[];
extern s32 viewer_active;
extern s32 viewer_text_shown;
extern u32 shape_count;

extern void viewer_init(void);
#endif
