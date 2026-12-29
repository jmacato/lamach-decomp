#include "translate.h"
#include "image.h"
#include "menu.h"
#include "text.h"

void test_select_start(void)
{
    text_locate(20, 20);
    text_printf("selectDo ...");
}

s32 test_select_update(void)
{
    return 0;
}

s32 test_select_end(void)
{
    tile_page_clear();
    return 0;
}
