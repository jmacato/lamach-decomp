#include "settings.h"
#include "menu.h"
#include "system.h"

#define SAME_GAME(a, b) (((a) & ~15) == ((b) & ~15))

void settings_accept(void)
{
    if (country_page_code == 0 && settings_eeprom.copy[0].settings.country != settings_default.country) {
        mem_copy(&settings_default, &game_settings, sizeof(Settings));
        settings_save();
        settings_were_reset = 1;
        return;
    }

    if (SAME_GAME(settings_eeprom.version, backup_version)) {
        mem_copy(&settings_eeprom.copy[0].settings, &game_settings, sizeof(Settings));
        settings_check_country();
        return;
    }

    mem_copy(&settings_default, &game_settings, sizeof(Settings));
    game_settings.country = settings_eeprom.copy[0].settings.country;
    if (settings_check_country())
        settings_save();
}
