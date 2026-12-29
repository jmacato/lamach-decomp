#include "settings.h"
#include "system.h"

void settings_reset(void)
{
    mem_copy(&settings_default, &game_settings, sizeof(Settings));
    settings_writes = 0;
    settings_save();
}
