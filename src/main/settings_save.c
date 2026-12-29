#include "settings.h"
#include "eeprom.h"
#include "system.h"

#define WRITE_LIMIT 10000
#define EEPROM_WORDS (sizeof(Eeprom) / 2)
#define OFFSET(type, field) ((u32)&((type *)0)->field)

const char backup_id[] = "M3SEGA";

s32 settings_save(void)
{
    Eeprom save;

    mem_copy(backup_id, save.id, sizeof(save.id));
    mem_copy(&game_settings, &save.copy[0].settings, sizeof(Settings));
    mem_copy(&game_settings, &save.copy[1].settings, sizeof(Settings));

    if (settings_writes < WRITE_LIMIT) {
        save.copy[0].writes = save.copy[1].writes = ++settings_writes;
        save.version = backup_version;
        save.sum = crc16(&save.copy[0], sizeof(SettingsCopy), 0);
        eeprom_write((const u16 *)&save, 0, EEPROM_WORDS);
        return 1;
    }

    eeprom_read(OFFSET(Eeprom, copy[0].settings), (u16 *)&game_settings, sizeof(Settings));
    return 0;
}
