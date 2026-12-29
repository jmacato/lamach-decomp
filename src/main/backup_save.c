#include "audit.h"
#include "system.h"

void backup_save(void)
{
    Backup save;

    mem_copy(backup_id, save.id, sizeof save.id);
    save.version = backup_version;
    bookkeeping.total_time = clock_now;
    mem_copy(&bookkeeping, &save.first, sizeof(Record));
    mem_copy(&bookkeeping, &save.second, sizeof(Record));
    save.sum = crc16(&save.first, sizeof(Record), 0);
    backup_write(&save, 0, sizeof(Backup));
    backup_frames = 0;
}
