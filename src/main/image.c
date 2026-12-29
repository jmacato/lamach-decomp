#include "translate.h"
#include "special.h"
#include "gamma.h"
#include "image.h"
#include "heap.h"
#include "matrix.h"
#include "sound.h"
#include "text.h"
#include "tiles.h"

typedef struct { u32 y : 2, x : 2; } Phase;

typedef struct Upload {
    u16 rows;
    u16 stride;
    u16 width;
    u16 *source;
    u32 *target;
    struct Upload *next;
} Upload;

typedef struct {
    u16 magic;
    u16 flags;
    s32 size;
    u8 pad[4];
    u8 table[256];
} Packed;

typedef struct {
    u16 tile;
    u16 width;
    u16 height;
    u16 *cells;
    u16 *palette;
} ImageSlot;

extern TrackballInput trackball_input;
extern u16 *tile_page_back;
extern u16 *tile_page_front;
extern s32 trackball_x;
extern s32 trackball_y;
extern s32 trackball_buttons;
extern s32 trackball_buttons_before;
extern s32 trackball_last_x;
extern s32 trackball_last_y;
extern s32 trackball_last_buttons;
extern Phase trackball_phases[3];
extern u16 image_count;
extern ImageSlot image_slots[];
extern s32 tile_page_changed;
extern s32 image_last_256_colors;
extern Upload *color_upload_first;
extern Upload *color_upload_last;
extern u32 unpack_bit;
extern const u8 *unpack_source;
extern u8 *unpack_output;
extern u8 *unpack_table;
extern u16 font_image;

extern u16 *text_control();

void trackball_interrupt(void);
void tile_page_clear(void);
void tile_page_swap(void);

/* A page holds the cells of a left and a right layer of 64 x 64 cells side by side. */
#define PAGE_WIDTH 128
#define PAGE_HEIGHT 64

#define IMAGE_MAX 128
#define NO_IMAGE 65535
#define TILE_LIMIT 0x3F00

#define READ_BIT() (unpack_source[unpack_bit >> 3] & unpack_bit_masks[unpack_bit++ & 7])

s32 trackball_init(void)
{
    trackball_x = trackball_y = trackball_last_x = trackball_last_y = 0;
    trackball_phases[0].x = trackball_phases[1].x = trackball_phases[2].x = 0;
    trackball_phases[0].y = trackball_phases[1].y = trackball_phases[2].y = 0;
    trackball_buttons_before = trackball_buttons = trackball_last_buttons = 0;
    irq0_set_handler(trackball_interrupt);
    return 0;
}

void trackball_interrupt(void)
{
    TrackballInput input;
    u32 change_x, change_y;

    trackball_buttons_before = trackball_buttons;
    input = *TRACKBALL;
    trackball_input.buttons = input.buttons;
    trackball_input.y = input.y;
    trackball_input.x = input.x;
    change_x = trackball_input.x ^ trackball_phases[0].x;
    change_y = trackball_input.y ^ trackball_phases[0].y;

    if (change_x == 1 || change_x == 2) {
        trackball_phases[2].x = trackball_phases[1].x;
        trackball_phases[1].x = trackball_phases[0].x;
        trackball_phases[0].x = trackball_input.x;
        if (trackball_phases[1].x == 0) {
            if (trackball_phases[0].x == 1 && trackball_phases[2].x == 2)
                trackball_x--;
            else if (trackball_phases[0].x == 2 && trackball_phases[2].x == 1)
                trackball_x++;
        } else if (trackball_phases[1].x == 3) {
            if (trackball_phases[0].x == 1 && trackball_phases[2].x == 2)
                trackball_x++;
            else if (trackball_phases[0].x == 2 && trackball_phases[2].x == 1)
                trackball_x--;
        }
    } else if (change_x == 3) {
        trackball_phases[2].x = 0;
        trackball_phases[1].x = 0;
        trackball_phases[0].x = 0;
    }

    if (change_y == 1 || change_y == 2) {
        trackball_phases[2].y = trackball_phases[1].y;
        trackball_phases[1].y = trackball_phases[0].y;
        trackball_phases[0].y = trackball_input.y;
        if (trackball_phases[1].y == 0) {
            if (trackball_phases[0].y == 1 && trackball_phases[2].y == 2)
                trackball_y++;
            else if (trackball_phases[0].y == 2 && trackball_phases[2].y == 1)
                trackball_y--;
        } else if (trackball_phases[1].y == 3) {
            if (trackball_phases[0].y == 1 && trackball_phases[2].y == 2)
                trackball_y--;
            else if (trackball_phases[0].y == 2 && trackball_phases[2].y == 1)
                trackball_y++;
        }
    } else if (change_y == 3) {
        trackball_phases[2].y = 0;
        trackball_phases[1].y = 0;
        trackball_phases[0].y = 0;
    }
    trackball_buttons = ~trackball_input.buttons & 3;
}

void trackball_read(s32 *x, s32 *y, s32 *step_x, s32 *step_y, s32 *held, s32 *pressed)
{
    *x = trackball_x;
    *y = trackball_y;
    *step_x = trackball_x - trackball_last_x;
    *step_y = trackball_y - trackball_last_y;
    *held = trackball_buttons;
    *pressed = ~trackball_last_buttons & trackball_buttons & 3;
    trackball_last_x = trackball_x;
    trackball_last_y = trackball_y;
    trackball_last_buttons = trackball_buttons;
}

void trackball_set_position(s32 x, s32 y)
{
    trackball_x = x;
    trackball_y = y;
}

void trackball_read_speed(f32 *speed_x, f32 *speed_y, s32 *held, s32 *pressed)
{
    s32 x, y, step_x, step_y;

    trackball_read(&x, &y, &step_x, &step_y, held, pressed);
    *speed_x = sin_radians(step_x / 127.0f * 1.5707963267948966);
    *speed_y = sin_radians(step_y / 127.0f * 1.5707963267948966);
}

void trackball_end(void)
{
}

const Color gamma_normal[256] = {
#include "assets/000C7E40.inc"
};
const Color gamma_bright[256] = {
#include "assets/000C8140.inc"
};

void gamma_load(s32 bright)
{
    u8 *red, *green, *blue;
    s32 i;

    red = heap_alloc(256);
    green = heap_alloc(256);
    blue = heap_alloc(256);
    if (bright) {
        for (i = 0; i < 256; i++) {
            red[i] = gamma_bright[i].red;
            green[i] = gamma_bright[i].green;
            blue[i] = gamma_bright[i].blue;
        }
    } else {
        for (i = 0; i < 256; i++) {
            red[i] = gamma_normal[i].red;
            green[i] = gamma_normal[i].green;
            blue[i] = gamma_normal[i].blue;
        }
    }
    gamma_write(red, green, blue);
    heap_free(red);
    heap_free(green);
    heap_free(blue);
}

void image_free_all(void)
{
    u8 *start = heap_start;
    u8 *end = start + (s32)heap_size;
    u32 i;
    u8 *cells;

    image_count = -1;
    for (i = 0; i < IMAGE_MAX; i++) {
        if (image_slots[i].tile >= image_first_tile) {
            cells = (u8 *)image_slots[i].cells;
            if (cells >= start && cells < end)
                heap_free(cells);
            image_slots[i].tile = -1;
            image_slots[i].cells = 0;
            if (image_count > i)
                image_count = i;
        }
    }
    if (image_count >= NO_IMAGE)
        image_count = 0;
    image_next_tile = image_first_tile;
    tile_page_clear();
    tile_page_swap();
    tile_page_clear();
}

void tile_page_clear(void)
{
    u32 *cells = (u32 *)tile_page_back;
    u32 i;

    for (i = 0; i < PAGE_WIDTH * PAGE_HEIGHT / 2; i++)
        *cells++ = 0;
    tile_page_changed = 1;
}

void tile_page_swap(void)
{
    u16 *swap = tile_page_back;

    tile_page_back = tile_page_front;
    tile_page_front = swap;
}

void tile_page_upload(void)
{
    Upload *upload;
    u16 count;
    u32 *to_left, *to;
    const u16 *from;
    u32 *left, *right;
    u32 row, column;

    count = 6;
    while ((upload = color_upload_first) && count) {
        to_left = upload->target;
        for (row = 0; row < upload->rows; row++) {
            to = to_left;
            from = upload->source;
            for (column = 0; column < upload->width; column++, to++, from++)
                store_le(*from, to);
            to_left += upload->stride;
        }
        color_upload_first = upload->next;
        heap_free(upload->source);
        heap_free(upload);
        count--;
    }
    if (color_upload_first == 0)
        color_upload_last = 0;

    if (tile_page_changed) {
        left = (u32 *)tile_page_front;
        if (left && color_upload_first == 0) {
            if (tile_page_whole) {
                to_left = PLANE_PAIRS(0);
                for (row = 0; row < PAGE_HEIGHT; row++) {
                    for (column = 0; column < PAGE_WIDTH / 2; column++, to_left++, left++)
                        store_le(*left, to_left);
                }
            } else {
                PlaneStatus left_status, right_status;

                { left_status = plane_get_status(0); }
                { right_status = plane_get_status(2); }
                left = (u32 *)tile_page_front;
                right = (u32 *)tile_page_front + PAGE_WIDTH / 4;
                to_left = PLANE_PAIRS(0);
                to = PLANE_PAIRS(2);
                switch (right_status.enabled << 1 | left_status.enabled) {
                case 1:
                    for (row = 0; row < PAGE_HEIGHT; row++) {
                        for (column = 0; column < PAGE_WIDTH / 4; column++, to_left++, left++)
                            store_le(*left, to_left);
                        left += PAGE_WIDTH / 4;
                    }
                    break;
                case 2:
                    for (row = 0; row < PAGE_HEIGHT; row++) {
                        for (column = 0; column < PAGE_WIDTH / 4; column++, to++, right++)
                            store_le(*right, to);
                        right += PAGE_WIDTH / 4;
                    }
                    break;
                case 3:
                    for (row = 0; row < PAGE_HEIGHT; row++) {
                        for (column = 0; column < PAGE_WIDTH / 4; column++, to_left++, left++, to++, right++) {
                            store_le(*left, to_left);
                            store_le(*right, to);
                        }
                        left += PAGE_WIDTH / 4;
                        right += PAGE_WIDTH / 4;
                    }
                    break;
                }
            }
            tile_page_changed = 0;
        }
    }
}

void image_init(void)
{
    u32 *tile;
    s32 i;

    if (TILE_CHIP->control & TILE_CHIP_640 << 24)
        tile_page_whole = 1;
    else
        tile_page_whole = 0;
    tile = TILE_PATTERN(0);
    for (i = 0; i < 64; i += 4)
        *tile++ = 0;
    store_le(0x8000, PALETTE);
    color_upload_first = color_upload_last = 0;
    tile_page_back = heap_alloc(PAGE_WIDTH * PAGE_HEIGHT * sizeof(u16));
    tile_page_front = heap_alloc(PAGE_WIDTH * PAGE_HEIGHT * sizeof(u16));
    image_first_tile = 256;
    for (i = 0; i < IMAGE_MAX; i++) {
        image_slots[i].tile = -1;
        image_slots[i].cells = 0;
    }
    image_free_all();
    image_last_256_colors = 0;
    tile_unpack_init();
}

void image_end(void)
{
    u8 *start = heap_start;
    u8 *end = start + (s32)heap_size;
    u32 i;
    u8 *cells;

    for (i = 0; i < IMAGE_MAX; i++) {
        cells = (u8 *)image_slots[i].cells;
        if (cells >= start && cells < end)
            heap_free(cells);
    }
    heap_free(tile_page_back);
    tile_page_back = 0;
}

u8 unpack_offsets[] = {
    0, 1, 3, 7, 16, 32, 64, 128,
};

const u8 unpack_bit_masks[] = { 1, 2, 4, 8, 16, 32, 64, 128 };

u8 image_unpack_byte(void)
{
    s32 bits, length;
    u8 value;

    for (value = bits = 0; bits < 8; bits++) {
        if (!READ_BIT())
            break;
    }
    switch (bits) {
    case 0:
        return unpack_table[0];
    case 8:
        return unpack_table[15];
    }
    length = bits;
    while (bits) {
        value <<= 1;
        if (READ_BIT())
            value |= 1;
        bits--;
    }
    value += unpack_offsets[length];
    return unpack_table[value];
}

Image *image_unpack(const Packed *file)
{
    u32 size = file->size;
    const u8 *from;
    u8 *to;
    u32 i;

    unpack_output = heap_alloc(size);
    unpack_table = heap_alloc(256);
    unpack_source = (const u8 *)file;
    from = file->table;
    unpack_bit = sizeof(Packed) * 8;
    for (i = 0; i < 256; i++)
        unpack_table[i] = *from++;
    to = unpack_output;
    for (i = 0; i < size; i++)
        *to++ = image_unpack_byte();
    heap_free(unpack_table);
    return (Image *)unpack_output;
}

void image_queue_colors(const Image *image)
{
    s32 rows, stride;
    u32 width, i;
    Upload *upload;
    const u16 *from;
    u16 *to;

    if (image->flags & IMAGE_256_COLORS) {
        rows = (image->tiles - 1) / 256 + 1;
        stride = 256;
    } else {
        rows = (image->tiles - 1) / 32 + 1;
        stride = 16;
    }
    width = image->colors;
    upload = heap_alloc(sizeof(Upload));
    upload->source = heap_alloc(width * 2);
    upload->target = PALETTE + image_next_tile;
    upload->rows = rows;
    upload->stride = stride;
    upload->width = width;
    from = IMAGE_DATA(image, image->color_data);
    to = upload->source;
    for (i = 0; i < width; i++)
        *to++ = *from++;

    upload->next = 0;
    if (color_upload_last)
        color_upload_last->next = upload;
    else
        color_upload_first = upload;
    color_upload_last = upload;
}

s32 image_upload_tiles(const Image *image)
{
    s32 tile;
    u32 size;
    const u8 *source;
    u32 *target;
    u32 i;
    const u16 *blocks;
    u16 count;
    s32 length, step;

    if (image_next_tile < TILE_LIMIT) {
        if ((image_last_256_colors || (image->flags & IMAGE_256_COLORS)) && (image_next_tile & 0xFF)) {
            image_next_tile = (image_next_tile & 0xFF00) + 0x100;
        } else if (image_next_tile & 15) {
            image_next_tile = (image_next_tile & 0xFFF0) + 0x10;
        }
        if (image->flags & IMAGE_256_COLORS) {
            size = image->tiles * 64;
            image_last_256_colors = 1;
        } else {
            size = image->tiles * 32;
            image_last_256_colors = 0;
        }
        tile = image_next_tile;
        source = IMAGE_DATA(image, image->tile_data);
        target = TILE_PIXELS + (tile >> 4) * 256;
        if (image->flags & IMAGE_BLOCKS) {
            blocks = (const u16 *)(image + 1);
            count = (image->flags >> 5) & 7;
            while (count) {
                length = *blocks++;
                step = *blocks++;
                tile_unpack(source, length, target, step);
                source += length;
                target = (u32 *)((u8 *)target + step);
                count--;
            }
        } else {
            for (i = 0; i < size; i += 4, target++, source += 4)
                store_le(*(const u32 *)source, target);
        }
        image_queue_colors(image);
        size >>= 5;
        image_next_tile += (size + 1) >> 1;
    } else {
        tile = 0;
    }
    return tile;
}

u16 *image_copy_cells(const Image *image)
{
    u32 count = image->width * image->height;
    const u16 *from = IMAGE_DATA(image, image->cells);
    u16 *cells = heap_alloc(count * 2);
    u16 *to = cells;
    u32 i;

    for (i = 0; i < count; i++)
        *to++ = *from++;
    return cells;
}

u16 image_load(const Image *file)
{
    u16 number = image_count;
    const Image *image = file;
    const Image *packed = image;
    const Image *part;

    if (image && image->magic == IMAGE_MAGIC && number <= IMAGE_MAX - 1) {
        while (image_count <= IMAGE_MAX - 1 && image_slots[image_count].tile < image_first_tile)
            image_count++;
        if (image->flags & IMAGE_PACKED)
            image = image_unpack((const Packed *)image);
        part = image;
        image_slots[image_count].cells = image_copy_cells(image);
        image_slots[image_count].width = image->width;
        image_slots[image_count].height = image->height;
        image_slots[image_count].tile = image_upload_tiles(image);
        if (image->palette)
            image_slots[image_count].palette = IMAGE_DATA(image, image->palette);
        while (part->next) {
            part = IMAGE_DATA(part, part->next);
            image_upload_tiles(part);
        }
        if (image != packed)
            heap_free(image);
        image_count++;
        return number;
    }
    return NO_IMAGE;
}

void image_draw(u16 x, u16 y, u16 number)
{
    const u16 *from;
    u16 *to;
    u16 tile, width, height;
    u16 i, j;

    if (number < image_count && x < PAGE_WIDTH && y < PAGE_HEIGHT) {
        from = image_slots[number].cells;
        tile = image_slots[number].tile;
        width = image_slots[number].width;
        height = image_slots[number].height;
        to = tile_page_back + y * PAGE_WIDTH + x;
        if (y + height > PAGE_HEIGHT - 1)
            height = PAGE_HEIGHT - y;
        for (i = 0; i < height; i++) {
            for (j = 0; j < width; j++, to++, from++)
                *to = *from + tile;
            to += PAGE_WIDTH - width;
        }
        tile_page_changed = 1;
    }
}

u16 image_load_draw(u16 x, u16 y, Image *file)
{
    u16 number = image_load(file);

    image_draw(x, y, number);
    return number;
}

void image_draw_part(u16 x, u16 y, u16 left, u16 top, u16 columns, u16 rows, u16 number)
{
    const u16 *from;
    u16 *to;
    u16 tile, width, height;
    u16 i, j;

    if (number < image_count && x < PAGE_WIDTH && y < PAGE_HEIGHT) {
        from = image_slots[number].cells;
        tile = image_slots[number].tile;
        width = image_slots[number].width;
        height = image_slots[number].height;
        to = tile_page_back + y * PAGE_WIDTH + x;
        if (left >= width || top >= height)
            return;
        if (left + columns > width)
            columns = width - left;
        if (top + rows > height)
            rows = height - top;
        if (y + rows > PAGE_HEIGHT - 1)
            rows = PAGE_HEIGHT - y;
        from += top * width;
        from += left;
        for (i = 0; i < rows; i++) {
            for (j = 0; j < columns; j++, to++, from++)
                *to = *from + tile;
            from += width - columns;
            to += PAGE_WIDTH - columns;
        }
        tile_page_changed = 1;
    }
}

void image_draw_frame(u16 x, u16 y, u16 height, u16 frame, u16 number)
{
    const u16 *from;
    u16 *to;
    u16 tile, width, frames;
    u16 i, j;

    if (number < image_count && x < PAGE_WIDTH && y < PAGE_HEIGHT) {
        from = image_slots[number].cells;
        tile = image_slots[number].tile;
        width = image_slots[number].width;
        frames = image_slots[number].height / height;
        to = tile_page_back + y * PAGE_WIDTH + x;
        if (frame >= frames)
            return;
        from += width * height * frame;
        if (y + height > PAGE_HEIGHT - 1)
            height = PAGE_HEIGHT - y;
        for (i = 0; i < height; i++) {
            for (j = 0; j < width; j++, to++, from++)
                *to = *from + tile;
            to += PAGE_WIDTH - width;
        }
        tile_page_changed = 1;
    }
}

void image_erase(u16 x, u16 y, u16 number)
{
    u16 *to;
    u16 width, height;
    u16 i, j;

    if (number < image_count && x < PAGE_WIDTH && y < PAGE_HEIGHT) {
        width = image_slots[number].width;
        height = image_slots[number].height;
        to = tile_page_back + y * PAGE_WIDTH + x;
        if (y + height > PAGE_HEIGHT - 1)
            height = PAGE_HEIGHT - y;
        for (i = 0; i < height; i++) {
            for (j = 0; j < width; j++, to++)
                *to = 0;
            to += PAGE_WIDTH - width;
        }
        tile_page_changed = 1;
    }
}

void tile_area_clear(u16 x, u16 y, u16 width, u16 height)
{
    u16 *to;
    u16 i, j;

    if (x < PAGE_WIDTH && y < PAGE_HEIGHT) {
        to = tile_page_back + y * PAGE_WIDTH + x;
        if (y + height > PAGE_HEIGHT - 1)
            height = PAGE_HEIGHT - y;
        for (i = 0; i < height; i++) {
            for (j = 0; j < width; j++)
                *to++ = 0;
            to += PAGE_WIDTH - width;
        }
        tile_page_changed = 1;
    }
}

u16 *image_get_palette(u16 number)
{
    if (number >= image_count)
        return 0;
    return image_slots[number].palette;
}

u16 *font_char_draw(u16 c, s32 color, u8 *column, u16 *cell)
{
    image_draw_part(*column, text_console.row, c & 15, c >> 4, 1, 1, font_image);
    if (*column >= text_console.last_column) {
        *column = 0;
        if (text_console.row++ > TEXT_ROWS - 2) {
            text_console.row = 0;
            cell = text_console.cursor;
        }
    } else {
        (*column)++;
        cell++;
    }
    return cell;
}

void font_text_draw(const u8 *text)
{
    u16 *cell = text_console.cursor;
    s32 color = text_console.color;
    u8 column = text_console.column;
    u32 c;

    while ((c = *text++)) {
        if (c < 32)
            cell = text_control(c, &column, cell);
        else
            cell = font_char_draw(c, color, &column, cell);
    }
    text_console.column = column;
    text_console.cursor = cell;
}

const struct {
    Image image;
    u8 tiles[150][64];
    u16 cells[11][16];
    u16 colors[256];
} font_data = {
    { IMAGE_MAGIC, IMAGE_256_COLORS, 150, 256, 16, 11, 0x20, 0x25A0, 0x2700, 0, 0 },
    {
#include "assets/000C8468.inc"
    },
    {
#include "assets/000CA9E8.inc"
    },
    {
#include "assets/000CAB48.inc"
    },
};

void font_init(void)
{
    image_first_tile = 0;
    image_free_all();
    font_image = image_load(&font_data.image);
    image_first_tile = 256;
    text_console.last_column = PAGE_WIDTH;
    image_free_all();
    text_set_output(font_text_draw);
}

void tile_page_fill(void)
{
    s32 i, cell;

    for (i = 0, cell = 0; i < PAGE_WIDTH * PAGE_HEIGHT; cell++, i++)
        tile_page_back[cell] = 2;
}
