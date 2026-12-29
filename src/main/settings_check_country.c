#include "settings.h"
#include "menu.h"

u8 settings_check_country(void)
{
    u8 ok = 1;

    if (country_page_code && !(countries_allowed & ok << game_settings.country)) {
        settings_were_reset = 1;
        if (countries_allowed & 1 << EXPORT)
            game_settings.country = EXPORT;
        else
            game_settings.country = JAPAN;
        settings_save();
        ok = 0;
    }
    return ok;
}
