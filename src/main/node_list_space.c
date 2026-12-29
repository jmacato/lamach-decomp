#include "render.h"

s32 node_list_space(void)
{
    return layer_current->list_end - layer_current->list_used;
}
