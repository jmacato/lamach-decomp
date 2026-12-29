#include "render.h"

extern u32 power_on[];

/* Packed models go to the start of the memory. address is the first free word in the polygon memory. */
void model_buffer_init(s32 address)
{
    model_buffer = power_on;
    model_address = address;
}
