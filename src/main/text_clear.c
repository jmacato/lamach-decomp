#include "text.h"
#include "system.h"

void text_clear(void)
{
    mem_fill_words(0, text_console.start, 2048);
    text_console.row = 0;
    text_console.column = 0;
    text_console.cursor = text_console.start;
}
