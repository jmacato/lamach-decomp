#include "settings.h"
#include "eeprom.h"
#include "system.h"

#define OLD_VERSION 0xA1100360
#define COPY_WORDS (sizeof(SettingsCopy) / 2)
#define FIRST_WORDS (sizeof(Eeprom) / 2 - COPY_WORDS)

void settings_load(void)
{
    settings_were_reset = 0;
    eeprom_read(0, (u16 *)&settings_eeprom, FIRST_WORDS);
    if (mem_compare(backup_id, &settings_eeprom, sizeof(settings_eeprom.id)) == 0) {
        settings_writes = settings_eeprom.copy[0].writes;
        if (crc16(&settings_eeprom.copy[0], sizeof(SettingsCopy), 0) == settings_eeprom.sum) {
            settings_accept();
        } else if ((settings_eeprom.version & ~15) == OLD_VERSION) {
            settings_accept();
        } else {
            eeprom_read(FIRST_WORDS, (u16 *)&settings_eeprom.copy[1], COPY_WORDS);
            if (crc16(&settings_eeprom.copy[1], sizeof(SettingsCopy), 0) == settings_eeprom.sum) {
                mem_copy(&settings_eeprom.copy[1].settings, &settings_eeprom.copy[0].settings,
                    sizeof(Settings));
                settings_writes = settings_eeprom.copy[1].writes;
                settings_accept();
            } else {
                mem_copy(&settings_default, &game_settings, sizeof(Settings));
                settings_save();
            }
        }
    } else {
        settings_reset();
    }
}
