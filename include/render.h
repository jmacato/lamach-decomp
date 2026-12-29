#ifndef RENDER_H
#define RENDER_H
/* The library for the graphics board: nodes, matrices, polygons and textures. */

#include "matrix.h"
#include "model.h"
#include "layer.h"

/* The memory of the chip on the bus, for the DMA. The chip itself counts in words. */
#define CHIP_START          0x88000000
#define CHIP_CULLING(word)  ((word) << 2 | 0x8C000000)
#define CHIP_VROM_TEXTURES  0x90000000
#define CHIP_TEXTURES       0x94000000
#define CHIP_POLYGONS(word) ((word) << 2 | 0x98000000)
#define CHIP_CONFIG         0x9C000000

/* The same memory for the processor. */
#define RENDER_STATUS       (*(u32 *)0x84000000)
#define CULLING_RAM(word)   ((u32 *)CHIP_CULLING(word))
#define POLYGON_RAM(word)   ((u32 *)CHIP_POLYGONS(word))

/* Word addresses in the culling memory. */
#define STATIC_WORD    0x60000
#define LAYER_WORD(n)  (0x800000 + (n) * LAYER_WORDS)
#define LOD_TABLE_WORD 0x800300
#define LIST_WORD      0x800600
#define NODE_WORD      0x800E00
#define MATRIX_WORD(n) (0x803600 + (n) * 12)

/* Word address of the color table in the polygon memory. */
#define COLOR_TABLE_WORD 1024

/* Matrix 0 is for the world and the next 12 for the layers. Kept matrices stay from frame to frame. */
#define MATRIX_KEPT  13
#define MATRIX_FRAME 397

/* A layer has a view and then the first node of its tree. */
#define LAYER_WORDS 64
#define VIEW_WORDS  48
#define NODE_WORDS  10

/* The serial number of the first static node. */
#define STATIC_SERIAL 0x300000

/* Flags in the address of a child, of the next node and of a list item. */
#define CHILD_MODEL 0x1000000
#define CHILD_LIST  0x4000000
#define NEXT_NONE   0x1000000
#define LIST_LAST   0x2000000

/* A flag in the texture offset of a node. */
#define TEXTURE_OFFSET_ON 0x8000

/* The largest radius: the node is always on the screen. */
#define RADIUS_ALWAYS 0x7FFF

/* A polygon has 7 words and 4 words for each corner. The flags are in its first and second word. */
#define POLYGON_WORDS 7
#define CORNER_WORDS  4

typedef struct {
    const void *data;
    u32 address;
    s32 words;
} PolygonSend;

/*
 * A model that reflects has a list: the width and height of the texture (f32), then a normal (f32) and a word address
 * for each corner, then REFLECTION_LIST_END. In a packed model, pointers to the texture places replace the addresses.
 */
typedef union {
    f32 value;
    s32 word;
    u32 *place;
} PackedReflection;

#define REFLECTION_LIST_END -1

/* The library loads polygons in blocks, one for each frame. */
#define POLYGON_BLOCK_WORDS 8192

typedef struct {
    s32 format : 6;
    u32 type : 2;
    s32 wide : 1;
    u32 bytes : 2;
    u32 page : 1, height : 3, width : 3, y : 7, x : 7;
} TextureHeader;

/* The first word of a texture, and its fields. */
typedef union {
    u32 word;
    TextureHeader bits;
} TextureWord;

/* How the pixels are packed: with DCT, or as runs of palette numbers. No flag means plain pixels. */
#define TEXTURE_DCT     0x80000000
#define TEXTURE_PALETTE 0x20000000

/* 16 bits for each pixel, and not 8. This is the bit wide of the header. */
#define TEXTURE_WIDE 0x800000

/* The size of a texture is 32 << height by 32 << width. */
#define TEXTURE_SIZE(n) (32 << (n))

enum {
    TEXTURE_GRAY = 0,
    TEXTURE_GRAY_MASK = 1,
    TEXTURE_GRAY_ALPHA = 2,
    TEXTURE_RGB = 4,
    TEXTURE_RGB_MASK = 5,
    TEXTURE_RGB_ALPHA = 6,
    TEXTURE_PALETTE_RGB = 8,
    TEXTURE_PALETTE_RGB_MASK = 9
};

/* The parts of a pixel with 5 bits for each color. */
#define TEXEL_BLUE  0x1F
#define TEXEL_GREEN 0x3E0
#define TEXEL_RED   0x7C00
#define TEXEL_MASK  0x8000

/* The first word of a packet for the texture port. The words after it hold the header and the pixels. */
#define PACKET_SIZE(words) ((words) << 3 | 4)

/* What a packet holds: all levels of a texture (no flag), one part of them or a gamma table. */
#define PACKET_HEADER  0x3FFFFFF
#define PACKET_TOP     0x1000000
#define PACKET_MIPMAPS 0x2000000
#define PACKET_GAMMA   0x80000000

/* position is the number of the next bit in word, which holds the 32 bits before next. */
typedef struct {
    const u8 *next;
    s32 position;
    u32 word;
} BitStream;

extern u32 layer_matrices[MATRIX_KEPT][12];

extern Node node_state;
extern s32 node_serial;
extern u16 node_radius_default;
extern u32 node_memory[];
extern s32 node_words;
extern u32 node_list_memory[];
extern u32 matrix_kept_memory[MATRIX_FRAME - MATRIX_KEPT][12];
extern s32 matrix_kept_count;
extern u32 matrix_frame_memory[][12];
extern s32 matrix_frame_count;
extern const f32 *lod_table;
extern s32 lod_table_words;
extern s32 lod_table_sends;
extern Node static_node_state;
extern s32 static_start;
extern s32 static_next;
extern s32 static_serial;
extern u32 polygon_send_count;
extern PolygonSend polygon_sends[];
extern u32 render_send_buffer[];
extern s32 texture_page_flip, texture_move_x, texture_move_y;
extern s32 (*texture_callback)();
extern s32 texture_level_width, texture_level_height;
extern s32 texture_image_width, texture_image_height;
extern s32 texture_wide;
extern u32 texture_format;
extern s32 texture_words_left;
extern s32 texture_unused;
extern u32 *texture_out;
extern TextureWord texture_header;
extern u32 *texture_packet;
extern u32 texture_packet_memory[];
extern const void *texture_image;
extern u16 texture_unpacked[];
extern s32 texture_palette;

extern s32 dct_format;
extern s32 dct_width, dct_height;
extern s32 dct_first, dct_step;
extern s32 dct_steps[8][8];
extern s32 dct_zero_count;
extern s32 dct_unused;
extern u16 *dct_colors;
extern u8 *dct_grays;
extern u8 dct_mask[];
extern u32 *model_buffer;
extern s32 model_address;

extern u8 render_status_bit_23;
extern u8 render_status_bit_24;
extern u8 render_status_bit_25;
extern u8 render_status_bit_26;
extern u8 render_status_bit_27;

extern void dma_wait(void);
extern void dma_copy(u32 to, const void *from, s32 words);
extern void dma_copy_swapped(u32 to, const void *from, s32 words);
extern void polygon_ram_set_writable(s32 on);
extern s32 frame_wait(void);
extern void vblank_wait(void);
extern u32 flip_wait(void);
extern s32 irq3_get_count(void);
extern Matrix *mat_current(void);

extern s32 render_config_set(s32 frame_words, s32 b, s32 c);
extern void render_start(s32 frames);
extern s32 render_init(void);
extern s32 render_setup(void);
extern s32 render_frame_begin(void);
extern void render_send_layers(void);
extern void render_send_matrices(void);
extern void render_send_nodes(void);
extern void render_send_polygons(void);
extern s32 render_frame_end(void);
extern void real3d_start(s32 mode);
extern s32 render_status_read(void);

extern void matrix_write(u32 *to, const Matrix *matrix);
extern s32 matrix_add(const Matrix *matrix);
extern u32 *matrix_set(u32 number, const Matrix *matrix);
extern s32 matrix_reserve(void);
extern void layer_set_spotlight(s32 color, s32 fog_color, s32 height, s32 width, f32 y, f32 x, f32 start, f32 range);
extern void layer_set_fog(s32 red, s32 green, s32 blue, f32 density, s32 ambient, s32 start);
extern void layer_set_matrix(const Matrix *matrix);

extern void node_write(u32 *to, const Node *node);
extern s32 node_lists_reset(void);
extern s32 node_draw_model(u32 model, s32 radius, const Matrix *matrix);
extern s32 node_draw_model_numbered(u32 model, s32 radius, s32 number);
extern s32 node_draw_list(u32 list, const Matrix *matrix);
extern s32 static_nodes_load(const u32 *data, u32 words);
extern void static_nodes_reset(void);

extern s32 polygons_send(const void *data, s32 address, s32 words);
extern void color_table_send(const u32 *colors, s32 count);
extern s32 model_words(const u32 *polygons);
extern void reflection_update(const PackedReflection *list, const Matrix *matrix);

extern void texture_out_put(u32 word);
extern s32 texture_words(u32 header, s32 level);
extern void texture_out_set(u32 *out);
extern s32 texture_write_next_level(const void *last, void *image);
extern u32 texture_unpack_palette(u16 *out, const u32 *packed, const u16 *palettes, s32 number);
extern u32 texture_unpack_dct(void *out, const u32 *packed);
extern u32 *texture_packet_get(s32 size);
extern const u32 **texture_load_top(const u32 **list, s32 wait);
extern s32 texture_load_mipmaps(s32 wait);
extern const u32 *texture_send_vrom(const u32 *items, s32 count);
extern s32 texture_write_top(u32 word, s32 words, const void *data);
extern s32 texture_write_first(u32 word, s32 words, const void *data);
extern void texture_half_rgb(u16 *to, const u16 *from);
extern void texture_half_rgb_mask(u16 *to, const u16 *from);
extern void texture_half_rgba(u16 *to, const u16 *from);
extern void texture_half_gray(u8 *to, const u8 *from);
extern void texture_half_gray_alpha(u8 *to, const u8 *from);
extern s32 texture_begin_mipmaps(u32 header, s32 words);
extern void texture_move_set(s32 flip, s32 x, s32 y);
extern void texture_palette_set(s32 number);

extern BitStream *bits_open(const u8 *data);
extern s32 bits_read_1(BitStream *stream);
extern s32 bits_read_2(BitStream *stream);
extern s32 bits_read_4(BitStream *stream);
extern s32 bits_read(BitStream *stream, s32 count);

extern void dct_mask_read(BitStream *stream, u8 *mask);
extern void dct_alpha_read(BitStream *stream, u8 *mask);

static __inline__ u16 bits_next_16(BitStream *stream)
{
    return *stream->next++ << 8 | *stream->next++;
}

static __inline__ u32 bits_next_32(BitStream *stream)
{
    u32 high = bits_next_16(stream) << 16;

    return bits_next_16(stream) | high;
}

/* Makes sure that word holds at least 16 new bits. */
static __inline__ void bits_fill(BitStream *stream)
{
    if ((u32)stream->position < 16) {
        u16 next = bits_next_16(stream);

        stream->position += 16;
        stream->word = stream->word << 16 | next;
    }
}

/* Moves a texture to another place on the texture sheet. */
static __inline__ void texture_move(TextureHeader *header)
{
    if (texture_page_flip)
        header->page = !header->page;
    header->x += texture_move_x;
    header->y += texture_move_y;
}

/* Write four pixels of a level: two in this line and two in the next one. */
static __inline__ void texture_put_16(const u16 *pixels)
{
    texture_out_put(pixels[0] << 16 | pixels[1]);
    texture_out_put(pixels[texture_level_width] << 16 | pixels[texture_level_width + 1]);
}

static __inline__ void texture_put_8(const u8 *pixels)
{
    texture_out_put(pixels[0] << 24 | pixels[1] << 16 | pixels[texture_level_width] << 8
                    | *(pixels + texture_level_width + 1));
}
#endif
