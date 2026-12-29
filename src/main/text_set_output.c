#include "text.h"

void text_set_output(void (*output)())
{
    TextConsole *console = &text_console;

    if (output == 0) {
        output = text_print;
    }
    console->output = output;
}
