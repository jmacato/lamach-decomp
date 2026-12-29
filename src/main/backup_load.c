#include "audit.h"
#include "settings.h"
#include "system.h"

s32 backup_load(void)
{
    Backup save;
    s32 result;

    interrupts_off();
    backup_read(0, &save, sizeof(Backup));
    if (mem_compare(save.id, backup_id, sizeof save.id) == 0
            && (save.version & ~7) == (backup_version & ~7) && settings_were_reset == 0) {
        if (save.sum == crc16(&save.first, sizeof(Record), 0)) {
            if (mem_compare(&save.first, &save.second, sizeof(Record)) != 0) {
                mem_copy(&save.first, &save.second, sizeof(Record));
                backup_write(&save, 0, sizeof(Backup));
            }
            mem_copy(&save.first, &bookkeeping, sizeof(Record));
            result = 0;
        } else if (save.sum == crc16(&save.second, sizeof(Record), 0)) {
            mem_copy(&save.second, &save.first, sizeof(Record));
            backup_write(&save, 0, sizeof(Backup));
            mem_copy(&save.first, &bookkeeping, sizeof(Record));
            result = 0;
        } else {
            bookkeeping_clear();
            result = -1;
        }
    } else {
        bookkeeping_clear();
        result = -1;
    }
    clock_now = bookkeeping.total_time;
    interrupts_on();
    return result;
}
