#include "render.h"
#include "gamma.h"

#define LOD_WORDS (sizeof lod_table_default / 4)

/* Four levels for each kind of model, from near to far: the size where a level ends and the fade speed. */
f32 lod_table_default[10][8] = {
    { 0.05f, 1.8181819f, 0.025f, 200.0f, 0.0028f, 238.09525f, 0.00001f, 100000.0f },
    { 0.05f, 1.8181819f, 0.025f, 200.0f, 0.0028f, 238.09525f, 0.00001f, 100000.0f },
    { 0.05f, 1.8181819f, 0.025f, 200.0f, 0.0125f, 238.09525f, 0.00001f, 100000.0f },
    { 0.05f, 1.8181819f, 0.025f, 200.0f, 0.0125f, 238.09525f, 0.00001f, 100000.0f },
    { 0.5f, 10.0f, 0.25f, 20.0f, 0.125f, 22.222221f, 0.00001f, 100000.0f },
    { 0.5f, 10.0f, 0.25f, 20.0f, 0.125f, 22.222221f, 0.00001f, 100000.0f },
    { 0.5f, 10.0f, 0.25f, 20.0f, 0.125f, 22.222221f, 0.00001f, 100000.0f },
    { 0.5f, 10.0f, 0.25f, 20.0f, 0.125f, 22.222221f, 0.00001f, 100000.0f },
    { 0.5f, 10.0f, 0.25f, 20.0f, 0.125f, 22.222221f, 0.00001f, 100000.0f },
    { 0.5f, 10.0f, 0.25f, 20.0f, 0.125f, 22.222221f, 0.00001f, 100000.0f },
};

s32 render_setup(void)
{
    s32 frame, i;

    vblank_wait();
    render_config_set(49148, 4, 0x30000);
    vblank_wait();
    vblank_wait();
    render_start(0);
    vblank_wait();
    vblank_wait();
    render_start(0);
    vblank_wait();
    vblank_wait();

    /* Two frames, one for each half of the memory. */
    layers_init();
    lod_table_sends = 0;
    for (frame = 0; frame < 2; frame++) {
        mat_init();
        render_frame_begin();
        for (i = 0; i < 16; i++)
            node_draw_model(0x200000, 4096, 0);
        render_frame_end();
        vblank_wait();
    }
    vblank_wait();
    vblank_wait();

    polygon_ram_set_writable(1);
    lod_table = lod_table_default[0];
    lod_table_words = LOD_WORDS;
    lod_table_sends = 4;
    vblank_wait();
    vblank_wait();
    gamma_table_reset();
    render_start(0);
    vblank_wait();
    vblank_wait();
    gamma_table_reset();
    render_start(0);
    vblank_wait();
    vblank_wait();
    dma_copy_swapped(CHIP_CULLING(LOD_TABLE_WORD), lod_table, lod_table_words);
    render_start(0);
    vblank_wait();
    vblank_wait();
    dma_copy_swapped(CHIP_CULLING(LOD_TABLE_WORD), lod_table, lod_table_words);
    render_start(0);
    vblank_wait();
    polygon_ram_set_writable(0);
    return 0;
}
